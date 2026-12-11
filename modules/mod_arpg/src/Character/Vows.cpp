#include "Character/Vows.h"
#include "Character/Bodyguard.h"

#include "ArpgConfig.h"
#include "Core/AffixEffects.h"
#include "Core/Vows.h"
#include "Loot/AffixEffects.h"
#include "Loot/AffixRoller.h"
#include "Loot/LootPet.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "ArpgHooks.h"
#include "Creature.h"
#include "Group.h"
#include "DatabaseEnv.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellHistory.h"
#include "Timer.h"
#include "Random.h"

#include <array>
#include <atomic>
#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <unordered_map>

namespace
{
    struct VowDef
    {
        Arpg::Character::VowInfo info;
        std::vector<Arpg::Loot::EffectLine> lines;
        std::string mechanic;               // a rule change in code (battle_caster, tumbler, warden)
        uint32 teachSpell = 0;              // a skill known while sworn (free, cooldown only)
        uint32 spell = 0;                   // the Vow's own buff (spell_dbc 910100 + id, gen_vow_spells.py)
        std::vector<int32> amounts;          // live amount per effect of that buff (aura*_amount; a dummy 0 when none)
        int32 extHealPct = 0;
    };

    struct Sworn
    {
        std::array<uint32, 2> vow{ { 0, 0 } };
        std::array<uint64, 2> switchedAt{ { 0, 0 } };
        bool loaded = false;
    };

    // What is on the character right now, so the next apply can take exactly that off again.
    struct Applied
    {
        std::vector<Arpg::Loot::EffectLine> lines;
        std::map<uint32, std::vector<int32>> auras;   // Vow buff spell -> amount per effect
        int32 extHealPct = 0;
        bool battleCaster = false;
        bool tumbler = false;
        bool warden = false;
        uint32 guardianReadyAt = 0;         // Guardian Angel: unix time the next save is ready
        uint32 fieldMedicReadyAt = 0;       // Field Medic: getMSTime of the next instant heal
        uint32 movingMs = 0;                // Momentum: time moving without a stop
        uint32 stillMs = 0;                 // ... and standing still
        std::set<std::string> mech;         // every mechanic of the sworn Vows (reaver, volley, arcing, executioner, ...)
        std::set<uint32> taught;            // skills a Vow taught (given back when the Vow goes, unless the class has them)
        uint32 lastCheck = 0;
        std::unordered_map<uint64, std::pair<uint32, time_t>> salvo;   // Opening Salvo: enemy -> first hit (getMSTime, unix time)
        uint32 purifierAt = 0;              // Purifier: getMSTime of the next removal
    };

    uint32 const SpellstrideBase = 910150;  // + class id: the class's "cast while moving" helper (gen_vow_spells.py)

    // Mechanics behind the g_damageVows gate (every damage / power hook checks it first, lock-free).
    bool IsDamageMechSet(std::set<std::string> const& m)
    {
        for (char const* k : { "reaver", "volley", "arcing", "executioner", "pyre", "echo", "packleader", "momentum", "phalanx",
                               "withering", "lingering", "contagion", "fester", "plaguebearer", "flanker", "salvo", "overdrive",
                               "ravenous", "soulbond", "restless", "chain_reaction", "bloodmagic" })
            if (m.count(k))
                return true;
        return false;
    }

    std::mutex g_lock;
    std::map<uint32, VowDef> g_defs;
    std::set<uint32> g_carriers;                        // every Vow buff spell
    // First slice (before the Vow buffs) held borrowed spells with our amounts; a saved character may still carry them.
    uint32 const LegacyCarriers[] = { 33779, 37075, 43833 };
    std::unordered_map<uint64, Sworn> g_sworn;
    std::unordered_map<uint64, Applied> g_applied;
    std::unordered_map<uint64, uint32> g_lastReminder;   // getMSTime of the companion's last "swear a Vow" line
    std::atomic<int> g_healVows{ 0 };        // characters with a heal / save mechanic (Martyr, Sanctuary, Overflow, Guardian, Field Medic)
    std::atomic<int> g_damageVows{ 0 };      // characters with a damage mechanic (Reaver, Volley, Arcing, Executioner)
    std::atomic<int> g_battleCasters{ 0 };   // characters with Battle Caster now (lock-free early exit: the hook runs every swing)

    uint64 Key(Player* p) { return p->GetGUID().GetCounter(); }

    void Rec(Player* p, std::string const& what) { Arpg::TestEvents::Record(p->GetGUID().GetCounter(), what); }

    Sworn LoadSworn(Player* p)
    {
        Sworn s;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT slot, vow, switched_at FROM character_arpg_vow WHERE guid = %u",
            p->GetGUID().GetCounter()))
            do
            {
                Field* f = r->Fetch();
                uint32 slot = f[0].GetUInt8();
                if (slot < 2)
                {
                    s.vow[slot] = f[1].GetUInt32();
                    s.switchedAt[slot] = f[2].GetUInt64();
                }
            } while (r->NextRow());
        s.loaded = true;
        return s;
    }

    Sworn SwornOf(Player* p)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_sworn.find(Key(p));
            if (it != g_sworn.end() && it->second.loaded)
                return it->second;
        }
        Sworn s = LoadSworn(p);
        std::lock_guard<std::mutex> l(g_lock);
        g_sworn[Key(p)] = s;
        return s;
    }

    int Slots(Player* p)
    {
        auto const& m9 = sArpgConfig.Get().m9;
        if (!m9.vowsEnabled)
            return 0;
        return Arpg::Core::VowSlotsAt(int(p->GetLevel()), int(m9.vowMinLevel), int(m9.vowSecondSlotLevel));
    }

    // True when the character's class learns this spell anyway (Paladin: Hammer of Justice, Monk: Roll) - never taken away.
    bool ClassSpell(Player* p, uint32 spell)
    {
        SkillLineAbilityMapBounds b = sSpellMgr->GetSkillLineAbilityMapBounds(spell);
        for (auto it = b.first; it != b.second; ++it)
            if (it->second->ClassMask && (it->second->ClassMask & p->GetClassMask()))
                return true;
        return false;
    }

    void SetBuff(Player* p, uint32 spell, std::vector<int32> const& amounts)
    {
        if (!sSpellMgr->GetSpellInfo(spell))
            return;
        if (amounts.empty())
        {
            p->RemoveAurasDueToSpell(spell);
            return;
        }
        Aura* a = p->GetAura(spell);
        if (!a)
            a = p->AddAura(spell, p);
        if (!a)
            return;
        a->SetMaxDuration(-1);
        a->SetDuration(-1);
        for (size_t i = 0; i < amounts.size() && i < MAX_SPELL_EFFECTS; ++i)
            if (AuraEffect* e = a->GetEffect(uint8(i)))
                if (e->GetAmount() != amounts[i])
                    e->ChangeAmount(amounts[i]);
    }

    // Takes off what was applied and puts on what the sworn Vows (in open slots) give now.
    // The mechanics of a player (heals, saves) - empty when none.
    std::set<std::string> MechsOf(Unit* u)
    {
        if (!u || u->GetTypeId() != TYPEID_PLAYER)
            return {};
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(u->GetGUID().GetCounter());
        return it == g_applied.end() ? std::set<std::string>() : it->second.mech;
    }

    // Gunslinger: ranged attacks (shots) use the main-hand melee weapon's damage and speed.
    void GunslingerDamage(Player* p, bool on)
    {
        Item* mh = p->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        ItemTemplate const* proto = mh ? mh->GetTemplate() : nullptr;
        if (proto && proto->IsRangedInventoryType())
            return;                                         // a real ranged weapon: the core already uses it
        float mn = BASE_MINDAMAGE, mx = BASE_MAXDAMAGE;
        uint32 delay = BASE_ATTACK_TIME;
        if (on && proto && proto->Class == ITEM_CLASS_WEAPON)
        {
            p->GetItemDamage(mn, mx, mh);
            delay = proto->Delay ? proto->Delay : BASE_ATTACK_TIME;
        }
        if (p->GetWeaponDamageRange(RANGED_ATTACK, MINDAMAGE) == mn && p->GetWeaponDamageRange(RANGED_ATTACK, MAXDAMAGE) == mx)
            return;
        p->SetBaseWeaponDamage(RANGED_ATTACK, MINDAMAGE, mn);
        p->SetBaseWeaponDamage(RANGED_ATTACK, MAXDAMAGE, mx);
        p->SetAttackTime(RANGED_ATTACK, delay);
        p->UpdateDamagePhysical(RANGED_ATTACK);
    }

    void Reapply(Player* p)
    {
        if (!p || !p->IsInWorld())
            return;
        Sworn const s = SwornOf(p);
        int const slots = Slots(p);
        std::vector<Arpg::Loot::EffectLine> lines;
        std::map<uint32, std::vector<int32>> auras;
        int32 ext = 0;
        bool battle = false, tumbler = false, warden = false;
        std::set<uint32> teach;
        std::set<std::string> mech;
        Applied old;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (int i = 0; i < slots; ++i)
            {
                auto it = g_defs.find(s.vow[i]);
                if (it == g_defs.end())
                    continue;
                lines.insert(lines.end(), it->second.lines.begin(), it->second.lines.end());
                auras[it->second.spell] = it->second.amounts;
                battle = battle || it->second.mechanic == "battle_caster";
                tumbler = tumbler || it->second.mechanic == "tumbler";
                warden = warden || it->second.mechanic == "warden";
                if (it->second.teachSpell)
                    teach.insert(it->second.teachSpell);
                if (!it->second.mechanic.empty())
                    mech.insert(it->second.mechanic);
                ext += it->second.extHealPct;
            }
            old = g_applied[Key(p)];
        }
        if (mech.count("spellstride"))     // the class's own "cast while moving" helper (its family = the class's spells)
            auras[SpellstrideBase + p->GetClass()] = { 100 };
        Arpg::Loot::ApplyEffectLines(p, old.lines, false);
        Arpg::Loot::ApplyEffectLines(p, lines, true);
        std::set<uint32> carriers;
        {
            std::lock_guard<std::mutex> l(g_lock);
            carriers = g_carriers;
        }
        for (uint32 spell : carriers)
        {
            auto it = auras.find(spell);
            SetBuff(p, spell, it == auras.end() ? std::vector<int32>() : it->second);
        }
        for (uint32 legacy : LegacyCarriers)   // permanent copies from the first slice only (a real buff has a duration)
            if (Aura* old = p->GetAura(legacy))
                if (old->GetMaxDuration() == -1)
                    p->RemoveAura(old);
        // Vow skills: learn the new ones, give back the ones no Vow teaches any more (a class spell stays).
        std::set<uint32> taught;
        for (uint32 spell : teach)
        {
            if (ClassSpell(p, spell))
                continue;                       // the class has it anyway (Paladin: Hammer of Justice, Monk: Roll)
            if (!p->HasSpell(spell))
                p->LearnSpell(spell, false);
            taught.insert(spell);               // also after a relog, when the saved spellbook already has it
        }
        for (uint32 spell : old.taught)
            if (!teach.count(spell) && p->HasSpell(spell) && !ClassSpell(p, spell))
                p->RemoveSpell(spell, false, false);
        bool wasUnstoppable = false, isUnstoppable = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            Applied& a = g_applied[Key(p)];
            if (IsDamageMechSet(a.mech) != IsDamageMechSet(mech))
                g_damageVows += IsDamageMechSet(mech) ? 1 : -1;
            auto healMech = [](std::set<std::string> const& m)
            {
                return m.count("martyr") || m.count("sanctuary") || m.count("overflow") || m.count("guardian") || m.count("fieldmedic");
            };
            if (healMech(a.mech) != healMech(mech))
                g_healVows += healMech(mech) ? 1 : -1;
            wasUnstoppable = a.mech.count("unstoppable") > 0;
            isUnstoppable = mech.count("unstoppable") > 0;
            a.mech = mech;
            a.taught = taught;
            a.tumbler = tumbler;
            a.warden = warden;
            a.lines = lines;
            a.auras = auras;
            a.extHealPct = ext;
            if (a.battleCaster != battle)
                g_battleCasters += battle ? 1 : -1;
            a.battleCaster = battle;
            a.lastCheck = getMSTime();
        }
        // Unstoppable: snare / root immunity (game calls outside the lock: removing auras runs our aura hooks).
        if (wasUnstoppable != isUnstoppable)
            for (Mechanics mc : { MECHANIC_SNARE, MECHANIC_ROOT })
                p->ApplySpellImmune(0, IMMUNITY_MECHANIC, mc, isUnstoppable);
        if (isUnstoppable && !wasUnstoppable)
            p->RemoveAurasWithMechanic((1 << MECHANIC_SNARE) | (1 << MECHANIC_ROOT));
        GunslingerDamage(p, mech.count("gunslinger") > 0);
        if (p->GetClass() == CLASS_DEATH_KNIGHT)
            p->UpdateRuneRegen();           // Overdrive: rune refresh speed (ArpgHooks::RuneRegenRate)
    }

    void Forget(Player* p)
    {
        bool unstoppable = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_applied.find(Key(p));
            unstoppable = it != g_applied.end() && it->second.mech.count("unstoppable");
        }
        if (unstoppable)
            for (Mechanics mc : { MECHANIC_SNARE, MECHANIC_ROOT })
                p->ApplySpellImmune(0, IMMUNITY_MECHANIC, mc, false);
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(Key(p));
        if (it != g_applied.end() && it->second.battleCaster)
            --g_battleCasters;
        if (it != g_applied.end())
        {
            auto const& m = it->second.mech;
            if (IsDamageMechSet(m))
                --g_damageVows;
            if (m.count("martyr") || m.count("sanctuary") || m.count("overflow") || m.count("guardian") || m.count("fieldmedic"))
                --g_healVows;
        }
        g_sworn.erase(Key(p));
        g_applied.erase(Key(p));
        g_lastReminder.erase(Key(p));
    }

    // Bots with Vows: the role's pool (config list of Vow ids) by the bot's specialization.
    std::vector<uint32> BotPool(Player* bot)
    {
        auto const& c = sArpgConfig.Get().m9;
        uint32 const spec = bot->GetTalentSpecialization();
        std::string list;
        switch (spec)
        {
            case 73: case 66: case 250: case 104: case 268: list = c.vowBotTank; break;                       // tanks
            case 65: case 256: case 257: case 264: case 105: case 270: list = c.vowBotHealer; break;          // healers
            case 253: case 254: case 255: list = c.vowBotRanged; break;                                     // hunters
            case 62: case 63: case 64: case 265: case 266: case 267: case 258: case 102: case 262:
                list = c.vowBotCaster; break;                                                                // casters
            default: list = c.vowBotMelee; break;
        }
        std::vector<uint32> out;
        std::istringstream in(list);
        std::string tok;
        while (std::getline(in, tok, ','))
            if (uint32 id = uint32(std::strtoul(tok.c_str(), nullptr, 10)))
                out.push_back(id);
        return out;
    }

    void AssignBotVows(Player* bot)
    {
        if (!sArpgConfig.Get().m9.vowBots || !bot || Arpg::Scaling::IsRealPlayer(bot))
            return;
        int const slots = Slots(bot);
        if (!slots)
            return;
        Sworn s = SwornOf(bot);
        std::vector<uint32> pool = BotPool(bot);
        for (int i = 0; i < slots; ++i)
        {
            if (s.vow[size_t(i)])
                continue;
            std::vector<uint32> pick;
            for (uint32 v : pool)
                if (v != s.vow[size_t(1 - i)])
                    pick.push_back(v);
            if (pick.empty())
                continue;
            std::string out;
            uint32 const v = pick[urand(0, uint32(pick.size() - 1))];
            if (Arpg::Character::SetVow(bot, i, v, true, out))
                s.vow[size_t(i)] = v;
        }
    }

    // Purifier: every Arpg.Vow.PurifierMs one harmful magic / curse / poison / disease effect on the character comes off.
    void Purify(Player* player)
    {
        uint32 const now = getMSTime();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_applied.find(Key(player));
            if (it == g_applied.end() || int32(now - it->second.purifierAt) < 0)
                return;
        }
        uint32 spell = 0;
        ObjectGuid caster;
        for (auto const& kv : player->GetAppliedAuras())
        {
            AuraApplication const* app = kv.second;
            SpellInfo const* si = app->GetBase()->GetSpellInfo();
            if (app->IsPositive() || si->IsPassive() || app->GetBase()->GetDuration() == -1)
                continue;
            if (si->Dispel == DISPEL_MAGIC || si->Dispel == DISPEL_CURSE || si->Dispel == DISPEL_DISEASE || si->Dispel == DISPEL_POISON)
            {
                spell = si->Id;
                caster = app->GetBase()->GetCasterGUID();
                break;
            }
        }
        if (!spell)
            return;
        player->RemoveAurasDueToSpell(spell, caster);
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_applied[Key(player)].purifierAt = now + sArpgConfig.Get().m9.vowPurifierMs;
        }
        Rec(player, "vow purifier removed=" + std::to_string(spell));
    }

    class ArpgVowPlayerScript : public PlayerScript
    {
    public:
        ArpgVowPlayerScript() : PlayerScript("arpg_vows") { }

        void OnLogin(Player* player) override
        {
            Forget(player);
            Reapply(player);   // also takes off carrier auras the save brought back
            AssignBotVows(player);
        }

        void OnLogout(Player* player) override
        {
            Applied old;
            {
                std::lock_guard<std::mutex> l(g_lock);
                old = g_applied[Key(player)];
            }
            Arpg::Loot::ApplyEffectLines(player, old.lines, false);
            Forget(player);
        }

        void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
        {
            Reapply(player);
            AssignBotVows(player);
        }

        // Owner 2026-12-03: "prompt the player if they have not taken a vow - the pet can tell them with a chat bubble and
        // repeat every minute or so". Out of combat, with an open slot left empty, every Arpg.Vow.ReminderSeconds.
        void Remind(Player* player)
        {
            uint32 const every = sArpgConfig.Get().m9.vowReminderS;
            if (!every || player->IsInCombat() || !player->IsAlive() || !Arpg::Scaling::IsRealPlayer(player))
                return;
            uint32 const now = getMSTime();
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_lastReminder.find(Key(player));
                if (it == g_lastReminder.end())
                {
                    g_lastReminder[Key(player)] = now;   // not right at login: the first line after one interval
                    return;
                }
                if (getMSTimeDiff(it->second, now) < every * 1000)
                    return;
                it->second = now;
            }
            int const slots = Slots(player);
            if (!slots)
                return;
            Sworn const s = SwornOf(player);
            int empty = -1;
            for (int i = 0; i < slots && empty < 0; ++i)
                if (!s.vow[size_t(i)])
                    empty = i;
            if (empty < 0)
                return;
            Creature* pet = Arpg::Loot::CompanionOf(player);
            if (!pet || !pet->IsInWorld() || !pet->IsWithinDistInMap(player, 40.0f))
                return;
            pet->Say(empty == 0 ? "You have not sworn a Vow yet. Talk to me and pick one - power, at a price."
                                : "Your second Vow slot is open. Talk to me to swear another Vow.", LANG_UNIVERSAL, player);
            Rec(player, "vow reminder slot=" + std::to_string(empty + 1));
        }

        // Keeps the Vow buffs up (removed by dispels, ...): every 2 s for characters with a Vow. Also the reminder.
        void OnUpdate(Player* player, uint32 diff) override
        {
            Remind(player);
            // Bodyguard / Mender Vows: keep their follower (or dismiss it once the Vow is gone); throttled to once a second inside.
            {
                bool bodyguard = false, mender = false;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_applied.find(Key(player));
                    bodyguard = it != g_applied.end() && it->second.mech.count("bodyguard") > 0;
                    mender = it != g_applied.end() && it->second.mech.count("mender") > 0;
                }
                Arpg::Character::BodyguardTick(player, bodyguard);
                Arpg::Character::MenderTick(player, mender);
            }
            if (g_damageVows.load())
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_applied.find(Key(player));
                if (it != g_applied.end() && it->second.mech.count("momentum"))
                {
                    Applied& a = it->second;
                    if (player->isMoving())
                    {
                        a.movingMs += diff;
                        a.stillMs = 0;
                    }
                    else
                    {
                        a.stillMs += diff;
                        if (a.stillMs >= sArpgConfig.Get().m9.vowMomentumStillMs)
                            a.movingMs = 0;
                    }
                }
            }
            std::map<uint32, std::vector<int32>> want;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_applied.find(Key(player));
                if (it == g_applied.end() || it->second.auras.empty() || getMSTimeDiff(it->second.lastCheck, getMSTime()) < 2000)
                    return;
                it->second.lastCheck = getMSTime();
                want = it->second.auras;
            }
            if (!player->IsAlive())
                return;
            for (auto const& w : want)
            {
                Aura* a = player->GetAura(w.first);
                bool ok = a != nullptr;
                for (size_t i = 0; ok && i < w.second.size() && i < MAX_SPELL_EFFECTS; ++i)
                {
                    AuraEffect* e = a->GetEffect(uint8(i));
                    ok = e && e->GetAmount() == w.second[i];
                }
                if (!ok)
                    SetBuff(player, w.first, w.second);
            }
            std::set<std::string> const mech = MechsOf(player);
            if (mech.count("gunslinger"))
                GunslingerDamage(player, true);   // after a weapon swap
            if (mech.count("purifier"))
                Purify(player);
        }
    };

    uint32 const SpellRollAura = 107427;     // Monk Roll's movement aura (spell_monk_roll casts it)
    uint32 const SpellShackle = 853;         // Hammer of Justice = Warden's Shackle
    uint32 const SpellTumblerBurst = 910120; // gen_vow_spells.py EXTRA

    bool Flag(Unit* u, bool Applied::*flag)
    {
        if (!u || u->GetTypeId() != TYPEID_PLAYER)
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(u->GetGUID().GetCounter());
        return it != g_applied.end() && it->second.*flag;
    }

    // The damage mechanics of a player attacker (empty when none or when our own code is dealing the damage).
    std::set<std::string> DamageMechs(Unit* attacker)
    {
        if (!g_damageVows.load() || !attacker || attacker->GetTypeId() != TYPEID_PLAYER || Arpg::Loot::InOurDamage())
            return {};
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(attacker->GetGUID().GetCounter());
        return it == g_applied.end() ? std::set<std::string>() : it->second.mech;
    }

    // The player and the members of their group in the same map within `range` of `center`.
    std::vector<Player*> GroupNear(Player* p, WorldObject* center, float range)
    {
        std::vector<Player*> out;
        if (Group* g = p->GetGroup())
        {
            for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                if (Player* m = ref->GetSource())
                    if (m->IsAlive() && m->IsInMap(p) && center->IsWithinDistInMap(m, range))
                        out.push_back(m);
        }
        else if (p->IsAlive() && center->IsWithinDistInMap(p, range))
            out.push_back(p);
        return out;
    }

    // Momentum: the bonus of a moving character (or the malus of a still one), percent.
    int32 MomentumPct(Unit* attacker)
    {
        auto const& c = sArpgConfig.Get().m9;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(attacker->GetGUID().GetCounter());
        if (it == g_applied.end() || !it->second.mech.count("momentum"))
            return 0;
        if (it->second.stillMs > 0)
            return c.vowMomentumStillPct;
        return std::min<int32>(c.vowMomentumMaxStacks, int32(it->second.movingMs / 1000)) * c.vowMomentumStepPct;
    }

    // Packleader: damage of a pet / guardian / totem whose owner swore it, percent (0 = not one).
    int32 PackPct(Unit* attacker)
    {
        if (!g_damageVows.load() || !attacker || attacker->GetTypeId() == TYPEID_PLAYER || Arpg::Loot::InOurDamage())
            return 0;
        Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner || owner == attacker)
            return 0;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(owner->GetGUID().GetCounter());
        return it != g_applied.end() && it->second.mech.count("packleader") ? sArpgConfig.Get().m9.vowPackleaderPct : 0;
    }

    // Executioner: more damage to low-health enemies, less to the rest.
    int64 ExecuteScaled(std::set<std::string> const& m, Unit* target, int64 damage)
    {
        if (!m.count("executioner") || !target)
            return damage;
        auto const& c = sArpgConfig.Get().m9;
        int32 pct = target->GetHealthPct() < float(c.vowExecuteBelowPct) ? c.vowExecuteBonusPct : c.vowExecuteAbovePct;
        return std::max<int64>(0, damage * (100 + pct) / 100);
    }

    // Opening Salvo: +SalvoPct % to an enemy for SalvoMs after the character's first hit on it, SalvoAfterPct % later.
    // dotApplied (unix time, 0 = a direct hit): a DoT keeps the bonus of the moment it was cast (MoP DoTs snapshot).
    int64 SalvoScaled(std::set<std::string> const& m, Unit* attacker, Unit* target, int64 d, time_t dotApplied = 0)
    {
        if (!m.count("salvo") || !target)
            return d;
        auto const& c = sArpgConfig.Get().m9;
        uint32 const nowMs = getMSTime();
        time_t const nowS = time(nullptr);
        bool early = true;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_applied.find(attacker->GetGUID().GetCounter());
            if (it == g_applied.end())
                return d;
            auto& map = it->second.salvo;
            if (map.size() > 300)           // forget enemies first hit more than a minute ago
                for (auto e = map.begin(); e != map.end();)
                    e = nowS - e->second.second > 60 ? map.erase(e) : std::next(e);
            auto f = map.find(target->GetGUID().GetRawValue());
            if (f == map.end())
                map[target->GetGUID().GetRawValue()] = { nowMs, nowS };
            else if (dotApplied)
                early = int64(dotApplied - f->second.second) * 1000 < int64(c.vowSalvoMs);
            else
                early = getMSTimeDiff(f->second.first, nowMs) < c.vowSalvoMs;
        }
        return std::max<int64>(0, d * (100 + (early ? c.vowSalvoPct : c.vowSalvoAfterPct)) / 100);
    }

    bool EliteOrBoss(Unit* u)
    {
        Creature* c = u ? u->ToCreature() : nullptr;
        return c && (c->isElite() || c->isWorldBoss() || c->IsDungeonBoss());
    }

    // Chain Reaction's price: less damage to elites and bosses.
    int64 EliteScaled(std::set<std::string> const& m, Unit* target, int64 d)
    {
        if (!m.count("chain_reaction") || !EliteOrBoss(target))
            return d;
        return std::max<int64>(0, d * (100 + sArpgConfig.Get().m9.vowChainReactionElitePct) / 100);
    }

    // Reaver: a share of the hit on every enemy near the target (up to ReaverMaxTargets); the target itself takes less.
    int64 ReaverSplash(Player* p, Unit* target, int64 damage, uint32 schoolMask)
    {
        auto const& c = sArpgConfig.Get().m9;
        uint32 const share = uint32(std::max<int64>(0, damage * c.vowReaverSplashPct / 100));
        uint32 n = 0;
        for (Unit* u : Arpg::Loot::HostilesNear(p, target, c.vowReaverRadius))
            if (u != target && n < c.vowReaverMaxTargets && Arpg::Loot::DealOurDamage(p, u, share, 0, schoolMask))
                ++n;
        if (n)
            Rec(p, "vow reaver splash=" + std::to_string(share) + " targets=" + std::to_string(n));
        return damage * c.vowReaverMainPct / 100;
    }

    // Volley / Arcing: the hit jumps to the nearest other enemy for ChainPct %.
    void Chain(Player* p, Unit* target, int64 damage, uint32 schoolMask, char const* what)
    {
        auto const& c = sArpgConfig.Get().m9;
        uint32 const share = uint32(std::max<int64>(0, damage * c.vowChainPct / 100));
        for (Unit* u : Arpg::Loot::HostilesNear(p, target, c.vowChainRadius))
            if (u != target && Arpg::Loot::DealOurDamage(p, u, share, 0, schoolMask))
            {
                Rec(p, std::string("vow ") + what + " chain=" + std::to_string(share));
                return;
            }
    }

    bool IsPeriodicDamage(SpellInfo const* si)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (si->Effects[i].IsAura() && (si->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE ||
                si->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT || si->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_LEECH))
                return true;
        return false;
    }

    // Withering / Plaguebearer: direct hits change (DoT ticks don't).
    int64 DirectScaled(std::set<std::string> const& m, int64 d)
    {
        auto const& c = sArpgConfig.Get().m9;
        if (m.count("withering"))
            d = d * (100 + c.vowWitherDirectPct) / 100;
        if (m.count("plaguebearer"))
            d = d * (100 + c.vowPlagueDirectPct) / 100;
        return std::max<int64>(0, d);
    }

    bool IsCrowdControl(SpellInfo const* si)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (!si->Effects[i].IsAura())
                continue;
            switch (si->Effects[i].ApplyAuraName)
            {
                case SPELL_AURA_MOD_STUN: case SPELL_AURA_MOD_FEAR: case SPELL_AURA_MOD_ROOT: case SPELL_AURA_MOD_DECREASE_SPEED:
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

    // Bloodbound: heals from someone else restore less (own leech, potions and regeneration are the receiver's own).
    class ArpgVowUnitScript : public UnitScript
    {
    public:
        ArpgVowUnitScript() : UnitScript("arpg_vows_unit") { }

        void OnAuraApply(Unit* unit, Aura* aura) override
        {
            if (!unit || !aura || aura->GetMaxDuration() <= 0)
                return;
            auto const& m9 = sArpgConfig.Get().m9;
            // Tumbler: a non-Monk's Roll is shorter than the Monk's (owner: "similar to panda roll, but shorter").
            if (aura->GetId() == SpellRollAura && unit->GetClass() != CLASS_MONK && Flag(unit, &Applied::tumbler))
            {
                int32 dur = std::max(100, int32(aura->GetMaxDuration() * int32(m9.vowRollDurationPct) / 100));
                aura->SetMaxDuration(dur);
                aura->SetDuration(dur);
                Rec(unit->ToPlayer(), "vow tumbler roll dur=" + std::to_string(dur));
                return;
            }
            // Lingering (+) / Contagion (-): the duration of DoTs the character casts.
            if (!aura->GetSpellInfo()->IsPositive() && IsPeriodicDamage(aura->GetSpellInfo()))
                if (Unit* dc = aura->GetCaster())
                    if (dc != unit)
                    {
                        std::set<std::string> const dm = DamageMechs(dc);
                        int32 pct = (dm.count("lingering") ? m9.vowLingerPct : 0) + (dm.count("contagion") ? m9.vowContagionDurationPct : 0);
                        if (pct)
                        {
                            int32 dur = std::max(1000, int32(int64(aura->GetMaxDuration()) * (100 + pct) / 100));
                            aura->SetMaxDuration(dur);
                            aura->SetDuration(dur);
                            Rec(dc->ToPlayer(), "vow dot spell=" + std::to_string(aura->GetId()) + " dur=" + std::to_string(dur));
                        }
                    }
            // Warden: crowd control the character casts lasts longer; Shackle (Hammer of Justice) is a short stun for others.
            if (aura->GetSpellInfo()->IsPositive() || !IsCrowdControl(aura->GetSpellInfo()))
                return;
            Unit* caster = aura->GetCaster();
            if (!caster || caster == unit || !Flag(caster, &Applied::warden))
                return;
            int32 dur = aura->GetId() == SpellShackle && caster->GetClass() != CLASS_PALADIN
                ? int32(m9.vowShackleS * 1000)
                : int32(int64(aura->GetMaxDuration()) * (100 + m9.vowWardenCcPct) / 100);
            aura->SetMaxDuration(dur);
            aura->SetDuration(dur);
            Rec(caster->ToPlayer(), "vow warden spell=" + std::to_string(aura->GetId()) + " dur=" + std::to_string(dur));
        }

        // Tumbler: after the roll, a short burst of speed (Tumbler's Burst).
        void OnAuraRemove(Unit* unit, AuraApplication* aurApp, AuraRemoveMode /*mode*/) override
        {
            if (!unit || !aurApp || aurApp->GetBase()->GetId() != SpellRollAura || !unit->IsAlive() || !Flag(unit, &Applied::tumbler))
                return;
            auto const& m9 = sArpgConfig.Get().m9;
            if (!m9.vowRollSpeedPct || !sSpellMgr->GetSpellInfo(SpellTumblerBurst))
                return;
            unit->RemoveAurasDueToSpell(SpellTumblerBurst);
            if (Aura* a = unit->AddAura(SpellTumblerBurst, unit))
            {
                int32 ms = int32(m9.vowRollSpeedS * 1000);
                a->SetMaxDuration(ms);
                a->SetDuration(ms);
                if (AuraEffect* e = a->GetEffect(0))
                    e->ChangeAmount(m9.vowRollSpeedPct);
                Rec(unit->ToPlayer(), "vow tumbler burst speed=" + std::to_string(m9.vowRollSpeedPct));
            }
        }

        // Guardian Angel: a group member (or the Vow's owner) who would die is saved at a share of their health.
        void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
        {
            Soulbond(attacker, victim, damage);
            KillVows(attacker, victim, damage);
            Plaguebearer(victim, damage);
            GuardianAngel(victim, damage);
        }

        // Soulbond: the character's pets / guardians take less; the character takes a share of the original hit instead.
        void Soulbond(Unit* attacker, Unit* victim, uint32& damage)
        {
            static thread_local bool t_in = false;
            if (t_in || !g_damageVows.load() || !victim || !damage || victim->GetTypeId() == TYPEID_PLAYER)
                return;
            Player* owner = victim->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (!owner || owner == victim || owner == attacker || !MechsOf(owner).count("soulbond"))
                return;
            auto const& c = sArpgConfig.Get().m9;
            uint32 const share = uint32(uint64(damage) * c.vowSoulbondSharePct / 100);
            damage = uint32(uint64(damage) * (100 - c.vowSoulbondPetPct) / 100);
            if (share && attacker && attacker->IsAlive() && owner->IsAlive() && owner->IsInMap(victim))
            {
                t_in = true;
                attacker->DealDamage(owner, share, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
                t_in = false;
                Rec(owner, "vow soulbond pet=" + std::to_string(damage) + " you=" + std::to_string(share));
            }
        }

        // Ravenous, Restless, Chain Reaction: the character (or its pet) lands a killing blow on a monster.
        void KillVows(Unit* attacker, Unit* victim, uint32 damage)
        {
            if (!g_damageVows.load() || !attacker || !victim || victim->GetTypeId() == TYPEID_PLAYER || !victim->IsAlive() ||
                damage < victim->GetHealth())
                return;
            Player* p = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
            std::set<std::string> const m = p ? DamageMechs(p) : std::set<std::string>();   // empty inside our own damage
            if (m.empty())
                return;
            auto const& c = sArpgConfig.Get().m9;
            if (m.count("ravenous"))
            {
                uint32 const heal = uint32(uint64(p->GetMaxHealth()) * c.vowRavenousHealPct / 100);
                if (heal && p->IsAlive())
                    Arpg::Loot::DealOurHeal(p, p, heal, 0);
                Powers const pt = p->GetPowerType();
                int32 const gain = int32(int64(p->GetMaxPower(pt)) * c.vowRavenousPowerPct / 100);
                if (gain > 0)
                    p->ModifyPower(pt, gain);
                Rec(p, "vow ravenous heal=" + std::to_string(heal) + " power=" + std::to_string(gain));
            }
            if (m.count("restless") && c.vowRestlessMs)
            {
                std::vector<uint32> ids;
                for (auto const& cd : p->GetSpellHistory()->GetCooldowns())
                    if (!cd.second.ItemId)
                        if (SpellInfo const* si = sSpellMgr->GetSpellInfo(cd.first))
                            if (std::max(si->RecoveryTime, si->CategoryRecoveryTime) >= c.vowRestlessMinMs)
                                ids.push_back(cd.first);
                for (uint32 id : ids)
                    p->ModifySpellCooldown(id, -int32(c.vowRestlessMs));
                Rec(p, "vow restless spells=" + std::to_string(ids.size()));
            }
            if (m.count("chain_reaction"))
            {
                uint32 const amount = (damage - uint32(victim->GetHealth())) + uint32(uint64(damage) * c.vowChainReactionPct / 100);
                Unit* best = nullptr;
                for (Unit* u : Arpg::Loot::HostilesNear(p, victim, c.vowChainReactionRadius))
                    if (u != victim && u->IsAlive() && (!best || victim->GetDistance(u) < victim->GetDistance(best)))
                        best = u;
                if (best && amount && Arpg::Loot::DealOurDamage(p, best, amount, 0, SPELL_SCHOOL_MASK_FIRE))
                    Rec(p, "vow chain_reaction dmg=" + std::to_string(amount));
            }
        }

        // Plaguebearer: an enemy dying with the character's DoTs passes them on (remaining time) to enemies nearby.
        void Plaguebearer(Unit* victim, uint32 damage)
        {
            if (!g_damageVows.load() || !victim || victim->GetTypeId() == TYPEID_PLAYER || damage < victim->GetHealth())
                return;
            struct Dot { Player* caster; uint32 spell; int32 left; };
            std::vector<Dot> dots;
            for (auto const& kv : victim->GetAppliedAuras())
            {
                Aura* a = kv.second->GetBase();
                Unit* c = a->GetCaster();
                if (c && c->GetTypeId() == TYPEID_PLAYER && IsPeriodicDamage(a->GetSpellInfo()) && a->GetDuration() > 0 &&
                    DamageMechs(c).count("plaguebearer"))
                    dots.push_back({ c->ToPlayer(), a->GetId(), a->GetDuration() });
            }
            auto const& cfg = sArpgConfig.Get().m9;
            for (Dot const& d : dots)
            {
                uint32 n = 0;
                for (Unit* u : Arpg::Loot::HostilesNear(d.caster, victim, cfg.vowPlagueRadius))
                {
                    if (u == victim || n >= cfg.vowPlagueTargets || u->HasAura(d.spell, d.caster->GetGUID()))
                        continue;
                    if (Aura* na = d.caster->AddAura(d.spell, u))
                    {
                        na->SetDuration(std::min(d.left, na->GetMaxDuration()));
                        ++n;
                    }
                }
                if (n)
                    Rec(d.caster, "vow plaguebearer spell=" + std::to_string(d.spell) + " spread=" + std::to_string(n));
            }
        }

        void GuardianAngel(Unit* victim, uint32& damage)
        {
            if (!victim || victim->GetTypeId() != TYPEID_PLAYER || damage < victim->GetHealth() || !g_healVows.load())
                return;
            Player* v = victim->ToPlayer();
            auto const& c = sArpgConfig.Get().m9;
            uint32 const now = uint32(time(nullptr));
            Player* guardian = nullptr;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto ready = [&](Player* who)
                {
                    auto it = g_applied.find(who->GetGUID().GetCounter());
                    return it != g_applied.end() && it->second.mech.count("guardian") && now >= it->second.guardianReadyAt;
                };
                if (ready(v))
                    guardian = v;
                else if (Group* g = v->GetGroup())
                    for (GroupReference* ref = g->GetFirstMember(); ref && !guardian; ref = ref->next())
                        if (Player* m = ref->GetSource())
                            if (m != v && m->IsAlive() && m->IsInMap(v) && m->IsWithinDistInMap(v, 40.0f) && ready(m))
                                guardian = m;
                if (!guardian)
                    return;
                g_applied[guardian->GetGUID().GetCounter()].guardianReadyAt = now + c.vowGuardianCooldownS;
            }
            uint32 const keep = std::max<uint32>(1, uint32(uint64(v->GetMaxHealth()) * c.vowGuardianSavePct / 100));
            damage = v->GetHealth() > keep ? v->GetHealth() - keep : 0;
            Rec(guardian, "vow guardian saved=" + v->GetName());
        }

        // White hits (melee and ranged auto attacks).
        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
        {
            if (int32 pack = PackPct(attacker))
            {
                damage = uint32(int64(damage) * (100 + pack) / 100);
                return;
            }
            std::set<std::string> const m = DamageMechs(attacker);
            if (m.empty() || !target || !damage)
                return;
            int64 d = DirectScaled(m, ExecuteScaled(m, target, damage));
            d = EliteScaled(m, target, SalvoScaled(m, attacker, target, d));
            if (m.count("momentum"))
                d = d * (100 + MomentumPct(attacker)) / 100;
            if (m.count("reaver"))
                d = ReaverSplash(attacker->ToPlayer(), target, d, SPELL_SCHOOL_MASK_NORMAL);
            damage = uint32(std::max<int64>(0, d));
        }

        // Spell hits: weapon abilities and shots (Reaver, Volley), single-target spells (Arcing), Executioner on all.
        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* si) override
        {
            if (attacker && attacker->GetTypeId() == TYPEID_PLAYER && si && Arpg::TestEvents::Enabled())
                Rec(attacker->ToPlayer(), "vow spellhook spell=" + std::to_string(si->Id) + " vows=" + std::to_string(g_damageVows.load()) +
                    " ours=" + std::to_string(Arpg::Loot::InOurDamage() ? 1 : 0) + " dmg=" + std::to_string(damage));
            if (int32 pack = PackPct(attacker))
            {
                damage = int32(std::min<int64>(int64(damage) * (100 + pack) / 100, INT32_MAX));
                return;
            }
            std::set<std::string> const m = DamageMechs(attacker);
            if (m.empty() || !target || damage <= 0 || !si)
                return;
            Player* p = attacker->ToPlayer();
            Rec(p, "vow spellhit spell=" + std::to_string(si->Id) + " class=" + std::to_string(si->DmgClass) + " dmg=" + std::to_string(damage));
            int64 d = DirectScaled(m, ExecuteScaled(m, target, damage));
            d = EliteScaled(m, target, SalvoScaled(m, attacker, target, d));
            if (m.count("momentum"))
                d = d * (100 + MomentumPct(attacker)) / 100;
            bool const weapon = si->DmgClass == SPELL_DAMAGE_CLASS_MELEE || si->DmgClass == SPELL_DAMAGE_CLASS_RANGED;
            if (weapon && m.count("reaver"))
                d = ReaverSplash(p, target, d, si->GetSchoolMask());
            if (si->DmgClass == SPELL_DAMAGE_CLASS_RANGED && m.count("volley"))
                Chain(p, target, d, si->GetSchoolMask(), "volley");
            if (si->DmgClass == SPELL_DAMAGE_CLASS_MAGIC && m.count("arcing") && !si->IsAffectingArea())
                Chain(p, target, d, si->GetSchoolMask(), "arcing");
            // Echo: the spell strikes again for a share of its damage (shown as the same spell in the combat log).
            if (si->DmgClass == SPELL_DAMAGE_CLASS_MAGIC && m.count("echo") && urand(1, 100) <= sArpgConfig.Get().m9.vowEchoChance)
            {
                uint32 echo = uint32(std::max<int64>(0, d * sArpgConfig.Get().m9.vowEchoPct / 100));
                if (Arpg::Loot::DealOurDamage(p, target, echo, si->Id, si->GetSchoolMask()))
                    Rec(p, "vow echo spell=" + std::to_string(si->Id) + " dmg=" + std::to_string(echo));
            }
            damage = int32(std::min<int64>(d, INT32_MAX));
        }

        // DoT ticks: Executioner.
        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* si) override
        {
            if (int32 pack = PackPct(attacker))
            {
                damage = int32(std::min<int64>(int64(damage) * (100 + pack) / 100, INT32_MAX));
                return;
            }
            std::set<std::string> const m = DamageMechs(attacker);
            if (m.empty() || !target || damage <= 0)
                return;
            auto const& c = sArpgConfig.Get().m9;
            int64 d = ExecuteScaled(m, target, damage);
            if (m.count("salvo") && si)
            {
                Aura* dot = target->GetAura(si->Id, attacker->GetGUID());
                d = SalvoScaled(m, attacker, target, d, dot ? std::max<time_t>(1, dot->GetApplyTime()) : time(nullptr));
            }
            d = EliteScaled(m, target, d);
            if (m.count("momentum"))
                d = d * (100 + MomentumPct(attacker)) / 100;
            if (m.count("withering"))
                d = d * (100 + c.vowWitherDotPct) / 100;
            Player* p = attacker->ToPlayer();
            if (m.count("fester") && (urand(1, 100) <= c.vowFesterChance || sArpgConfig.Get().forceProcs))
            {
                d *= 2;
                Rec(p, "vow fester double=" + std::to_string(d));
            }
            if (m.count("contagion"))
            {
                uint32 const share = uint32(std::max<int64>(0, d * c.vowContagionPct / 100));
                uint32 n = 0;
                for (Unit* u : Arpg::Loot::HostilesNear(p, target, c.vowContagionRadius))
                    if (u != target && n < 5 && Arpg::Loot::DealOurDamage(p, u, share, 0, SPELL_SCHOOL_MASK_SHADOW))
                        ++n;
                if (n)
                    Rec(p, "vow contagion splash=" + std::to_string(share) + " targets=" + std::to_string(n));
            }
            damage = int32(std::min<int64>(d, INT32_MAX));
        }

        void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
        {
            HealerVows(healer, receiver, gain);
            ReceiverVows(healer, receiver, gain);
        }

        // Martyr's Oath, Sanctuary, Overflow: the healer's Vows.
        void HealerVows(Unit* healer, Unit* receiver, uint32& gain)
        {
            if (!gain || !receiver || !healer || !g_healVows.load() || Arpg::Loot::InOurDamage() || healer->GetTypeId() != TYPEID_PLAYER)
                return;
            std::set<std::string> const m = MechsOf(healer);
            if (m.empty())
                return;
            Player* p = healer->ToPlayer();
            auto const& c = sArpgConfig.Get().m9;
            if (m.count("martyr"))
                gain = uint32(std::max<int64>(0, int64(gain) * (100 + (receiver == healer ? c.vowMartyrSelfPct : c.vowMartyrOtherPct)) / 100));
            if (receiver == healer)
                return;
            if (m.count("sanctuary"))
            {
                uint32 const share = uint32(int64(gain) * c.vowSanctuaryPct / 100);
                uint32 n = 0;
                for (Player* ally : GroupNear(p, receiver, c.vowSanctuaryRadius))
                    if (ally != receiver && n < 5)
                    {
                        Arpg::Loot::DealOurHeal(p, ally, share, 0);
                        ++n;
                    }
                if (n)
                    Rec(p, "vow sanctuary heal=" + std::to_string(share) + " allies=" + std::to_string(n));
            }
            if (m.count("overflow"))
            {
                uint64 const missing = receiver->GetMaxHealth() - receiver->GetHealth();
                if (gain > missing)
                {
                    uint32 shield = uint32(std::min<uint64>(gain - missing, uint64(receiver->GetMaxHealth()) * c.vowOverflowMaxPct / 100));
                    if (Aura* a = receiver->GetAura(910121))
                        shield = uint32(std::min<uint64>(uint64(a->GetEffect(0) ? a->GetEffect(0)->GetAmount() : 0) + shield,
                            uint64(receiver->GetMaxHealth()) * c.vowOverflowMaxPct / 100));
                    receiver->RemoveAurasDueToSpell(910121);
                    if (Aura* a = p->AddAura(910121, receiver))
                        if (AuraEffect* e = a->GetEffect(0))
                            e->ChangeAmount(int32(shield));
                    Rec(p, "vow overflow shield=" + std::to_string(shield));
                }
            }
        }

        void ReceiverVows(Unit* healer, Unit* receiver, uint32& gain)
        {
            if (!receiver || healer == receiver || !gain || receiver->GetTypeId() != TYPEID_PLAYER)
                return;
            int32 pct = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_applied.find(receiver->GetGUID().GetCounter());
                if (it == g_applied.end() || !it->second.extHealPct)
                    return;
                pct = it->second.extHealPct;
            }
            uint32 const before = gain;
            gain = Arpg::Core::ScaleExternalHeal(gain, pct);
            Rec(receiver->ToPlayer(), "vow external heal " + std::to_string(before) + "->" + std::to_string(gain));
        }
    };
}

namespace Arpg::Character
{
    std::string LoadVows()
    {
        std::map<uint32, VowDef> defs;
        std::set<uint32> carriers;
        if (QueryResult r = WorldDatabase.Query("SELECT id, name, boon, price, line1_effect, line1_value, line2_effect, line2_value, "
            "line3_effect, line3_value, line4_effect, line4_value, aura1_spell, aura1_amount, aura2_spell, aura2_amount, "
            "aura3_spell, aura3_amount, ext_heal_pct, spell, mechanic, teach_spell, `requires`, category FROM arpg_vow ORDER BY sort, id"))
            do
            {
                Field* f = r->Fetch();
                VowDef d;
                d.info.id = f[0].GetUInt32();
                d.info.name = f[1].GetString();
                d.info.boon = f[2].GetString();
                d.info.price = f[3].GetString();
                for (int i = 0; i < 4; ++i)
                {
                    Core::Effect e = Core::EffectFromName(f[4 + i * 2].GetString());
                    if (e != Core::Effect::None && f[5 + i * 2].GetInt32())
                        d.lines.push_back({ int(e), f[5 + i * 2].GetInt32() });
                }
                // Effects of the Vow buff, in gen_vow_spells.py's order: one per aura template, else a dummy.
                for (int i = 0; i < 3; ++i)
                    if (f[12 + i * 2].GetUInt32())
                        d.amounts.push_back(f[13 + i * 2].GetInt32());
                if (d.amounts.empty())
                    d.amounts.push_back(0);
                d.extHealPct = f[18].GetInt32();
                d.spell = f[19].GetUInt32();
                d.mechanic = f[20].GetString();
                d.teachSpell = f[21].GetUInt32();
                d.info.requirement = f[22].GetString();
                d.info.category = f[23].GetString();
                d.info.spell = f[19].GetUInt32();
                if (d.spell)
                    carriers.insert(d.spell);
                for (uint32 cls = 1; cls <= 11; ++cls)   // Spellstride's per-class helpers come and go like Vow buffs
                    if (sSpellMgr->GetSpellInfo(SpellstrideBase + cls))
                        carriers.insert(SpellstrideBase + cls);
                defs[d.info.id] = d;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_defs = defs;
        g_carriers = carriers;
        return "vows=" + std::to_string(defs.size());
    }

    // ArpgHooks::HitDealt: Pyre (the attacker's crits explode), Phalanx (the victim's blocks strike back).
    static void HitDealtHook(Unit* attacker, Unit* victim, uint32 damage, bool crit, uint32 blocked, SpellInfo const* /*spell*/)
    {
        if (!g_damageVows.load() || !attacker || !victim || Arpg::Loot::InOurDamage())
            return;
        auto const& c = sArpgConfig.Get().m9;
        bool const force = sArpgConfig.Get().forceProcs;   // tests: every hit counts as a crit / block
        if ((crit || force) && damage && attacker->GetTypeId() == TYPEID_PLAYER && DamageMechs(attacker).count("pyre"))
        {
            Player* p = attacker->ToPlayer();
            uint32 const share = uint32(int64(damage) * c.vowPyrePct / 100);
            uint32 n = 0;
            for (Unit* u : Arpg::Loot::HostilesNear(p, victim, c.vowPyreRadius))
                if (u != victim && n < 5 && Arpg::Loot::DealOurDamage(p, u, share, 0, SPELL_SCHOOL_MASK_FIRE))
                    ++n;
            Rec(p, "vow pyre dmg=" + std::to_string(share) + " targets=" + std::to_string(n));
        }
        if ((blocked || force) && victim->GetTypeId() == TYPEID_PLAYER && DamageMechs(victim).count("phalanx"))
        {
            Player* p = victim->ToPlayer();
            uint32 const back = uint32(int64(blocked ? blocked : damage) * c.vowPhalanxPct / 100);
            if (Arpg::Loot::DealOurDamage(p, attacker, back, 0, SPELL_SCHOOL_MASK_NORMAL))
                Rec(p, "vow phalanx strike back=" + std::to_string(back));
        }
    }

    // ArpgHooks::CastTime (chained after the monster mechanics' hook): Field Medic - every N seconds a heal is instant.
    ArpgHooks::CastTimeFn g_prevCastTime = nullptr;
    static void CastTimeHook(Unit* caster, uint32 spellId, int32& castTime)
    {
        if (g_prevCastTime)
            g_prevCastTime(caster, spellId, castTime);
        if (castTime <= 0 || !caster || caster->GetTypeId() != TYPEID_PLAYER || !g_healVows.load())
            return;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si || !si->HasEffect(SPELL_EFFECT_HEAL))
            return;
        uint32 const now = getMSTime();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_applied.find(caster->GetGUID().GetCounter());
            if (it == g_applied.end() || !it->second.mech.count("fieldmedic") || int32(now - it->second.fieldMedicReadyAt) < 0)
                return;
            it->second.fieldMedicReadyAt = now + sArpgConfig.Get().m9.vowFieldMedicCooldownS * 1000;
        }
        castTime = 0;
        Rec(caster->ToPlayer(), "vow fieldmedic instant spell=" + std::to_string(spellId));
    }

    // ArpgHooks::WeaponFitsSpell: Gunslinger - a melee weapon fits abilities that need a bow / gun / crossbow (not Auto Shot).
    uint32 const RangedOnlyMask = (1u << ITEM_SUBCLASS_WEAPON_BOW) | (1u << ITEM_SUBCLASS_WEAPON_GUN) |
        (1u << ITEM_SUBCLASS_WEAPON_THROWN) | (1u << ITEM_SUBCLASS_WEAPON_CROSSBOW);
    static bool WeaponFitsSpellHook(Player* owner, ItemTemplate const* proto, SpellInfo const* si)
    {
        if (!owner || !proto || !si || si->Id == 75 || proto->Class != ITEM_CLASS_WEAPON || si->EquippedItemClass != ITEM_CLASS_WEAPON)
            return false;
        uint32 const mask = uint32(si->EquippedItemSubClassMask);
        if (!(mask & RangedOnlyMask) || (mask & ~RangedOnlyMask & ~(1u << ITEM_SUBCLASS_WEAPON_WAND)))
            return false;                                   // not a ranged-only requirement
        if ((1u << proto->SubClass) & (RangedOnlyMask | (1u << ITEM_SUBCLASS_WEAPON_WAND)))
            return false;                                   // a ranged weapon fits by itself
        return MechsOf(owner).count("gunslinger") > 0;
    }

    // ArpgHooks::SpellMaxRange: Gunslinger shots fired with a melee weapon reach only Arpg.Vow.GunslingerRange yards (owner
    // 2026-12-04: "a melee hunter"). With a bow / gun / crossbow in hand the shot keeps its own range.
    static void SpellMaxRangeHook(Unit* caster, SpellInfo const* si, float& maxRange)
    {
        if (!caster || !si || caster->GetTypeId() != TYPEID_PLAYER || si->Id == 75 || si->EquippedItemClass != ITEM_CLASS_WEAPON)
            return;
        uint32 const mask = uint32(si->EquippedItemSubClassMask);
        if (!(mask & RangedOnlyMask) || (mask & ~RangedOnlyMask & ~(1u << ITEM_SUBCLASS_WEAPON_WAND)))
            return;                                         // not a shot that needs a ranged weapon
        float const range = sArpgConfig.Get().m9.vowGunslingerRange;
        if (range <= 0.0f || maxRange <= range)
            return;
        Player* p = caster->ToPlayer();
        Item* weapon = p->GetWeaponForAttack(RANGED_ATTACK);   // MoP: the main-hand slot
        if (!weapon || ((1u << weapon->GetTemplate()->SubClass) & (RangedOnlyMask | (1u << ITEM_SUBCLASS_WEAPON_WAND))))
            return;                                         // a real ranged weapon: normal range
        if (MechsOf(p).count("gunslinger"))
            maxRange = range;
    }

    // ArpgHooks::SwingWhileCasting: Battle Caster swings while casting / channelling and keeps its swing timer after casts.
    static bool SwingWhileCastingHook(Unit* unit)
    {
        if (!g_battleCasters.load() || !unit || unit->GetTypeId() != TYPEID_PLAYER)
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(unit->GetGUID().GetCounter());
        return it != g_applied.end() && it->second.battleCaster;
    }

    // Flanker: "must be behind the target" abilities work from any side.
    static bool IgnoreBehindHook(Unit* caster, SpellInfo const* /*si*/)
    {
        return g_damageVows.load() && caster && caster->GetTypeId() == TYPEID_PLAYER && MechsOf(caster).count("flanker");
    }

    // Overdrive: more rage, energy, focus and runic power from every gain (passive energy / focus regen: the buff's auras).
    static void PowerGainHook(Unit* unit, int32 power, int32& dVal)
    {
        if (!g_damageVows.load() || !unit || unit->GetTypeId() != TYPEID_PLAYER ||
            (power != POWER_RAGE && power != POWER_ENERGY && power != POWER_FOCUS && power != POWER_RUNIC_POWER))
            return;
        if (MechsOf(unit).count("overdrive"))
            dVal = int32(int64(dVal) * (100 + sArpgConfig.Get().m9.vowOverdrivePct) / 100);
    }

    static float RuneRegenRateHook(Player* player)
    {
        if (!g_damageVows.load() || !player || !MechsOf(player).count("overdrive"))
            return 1.0f;
        return 1.0f + float(sArpgConfig.Get().m9.vowOverdrivePct) / 100.0f;
    }

    // Blood Magic: part of a mana cost is paid with health (never the last of it).
    static void SpellPowerCostHook(Unit* caster, SpellInfo const* si, int32 power, int32& cost)
    {
        if (!g_damageVows.load() || power != POWER_MANA || cost <= 0 || !caster || caster->GetTypeId() != TYPEID_PLAYER ||
            !MechsOf(caster).count("bloodmagic"))
            return;
        auto const& c = sArpgConfig.Get().m9;
        int32 const part = int32(int64(cost) * c.vowBloodMagicPct / 100);
        uint64 const health = uint64(part) * uint32(c.vowBloodMagicHealth);
        if (!part || caster->GetHealth() <= health + 1)
            return;                         // not enough health left: the whole cost stays mana
        caster->ModifyHealth(-int32(std::min<uint64>(health, INT32_MAX)));
        cost -= part;
        Rec(caster->ToPlayer(), "vow bloodmagic spell=" + std::to_string(si ? si->Id : 0) + " mana=" + std::to_string(cost) +
            " health=" + std::to_string(health));
    }

    void InstallVows()
    {
        new ArpgVowPlayerScript();
        new ArpgVowUnitScript();
        ArpgHooks::SwingWhileCasting = &SwingWhileCastingHook;
        ArpgHooks::HitDealt = &HitDealtHook;
        ArpgHooks::WeaponFitsSpell = &WeaponFitsSpellHook;
        ArpgHooks::SpellMaxRange = &SpellMaxRangeHook;
        ArpgHooks::IgnoreBehind = &IgnoreBehindHook;
        ArpgHooks::PowerGain = &PowerGainHook;
        ArpgHooks::RuneRegenRate = &RuneRegenRateHook;
        ArpgHooks::SpellPowerCost = &SpellPowerCostHook;
        g_prevCastTime = ArpgHooks::CastTime;   // the monster mechanics' hook (installed earlier) keeps running
        ArpgHooks::CastTime = &CastTimeHook;
    }

    std::vector<VowInfo> AllVows()
    {
        std::vector<std::pair<uint32, VowInfo>> v;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& d : g_defs)
                v.emplace_back(d.first, d.second.info);
        }
        std::vector<VowInfo> out;
        for (auto const& x : v)
            out.push_back(x.second);
        return out;
    }

    bool VowAllowedFor(Player* player, VowInfo const& vow, std::string& why)
    {
        if (Core::VowAllowed(vow.requirement, int(player->GetClass()), player->GetTalentSpecialization()))
            return true;
        why = vow.requirement == "mana" ? "needs a spec that uses mana" : vow.requirement == "no_mana" ? "not for specs that use mana"
                                                                      : "not available";
        return false;
    }

    int VowSlots(Player* player) { return Slots(player); }

    uint32 SwornVow(Player* player, int slot)
    {
        if (slot < 0 || slot > 1)
            return 0;
        return SwornOf(player).vow[size_t(slot)];
    }

    bool SetVow(Player* player, int slot, uint32 vow, bool force, std::string& out)
    {
        if (slot < 0 || slot > 1)
        {
            out = "slot must be 1 or 2";
            return false;
        }
        int const slots = Slots(player);
        if (slot >= slots)
        {
            auto const& m9 = sArpgConfig.Get().m9;
            out = slot == 0 ? "Vows open at level " + std::to_string(m9.vowMinLevel)
                            : (m9.vowSecondSlotLevel ? "the second Vow opens at level " + std::to_string(m9.vowSecondSlotLevel) : "no second Vow slot");
            return false;
        }
        std::string name = "none";
        if (vow)
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_defs.find(vow);
            if (it == g_defs.end())
            {
                out = "unknown Vow " + std::to_string(vow);
                return false;
            }
            name = it->second.info.name;
            if (!force && !VowAllowedFor(player, it->second.info, out))
                return false;
        }
        Sworn s = SwornOf(player);
        if (vow && s.vow[size_t(1 - slot)] == vow)
        {
            out = "already sworn in the other slot";
            return false;
        }
        if (s.vow[size_t(slot)] == vow)
        {
            out = "already sworn";
            return false;
        }
        if (player->IsInCombat() && !force)
        {
            out = "not in combat";
            return false;
        }
        uint64 const now = uint64(time(nullptr));
        if (!force)
            if (uint32 wait = Core::VowSwitchWait(now, s.switchedAt[size_t(slot)], sArpgConfig.Get().m9.vowSwitchCooldownS))
            {
                out = "you can change this Vow in " + std::to_string(wait) + " s";
                return false;
            }
        s.vow[size_t(slot)] = vow;
        s.switchedAt[size_t(slot)] = now;
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_sworn[Key(player)] = s;
        }
        if (vow)
            CharacterDatabase.PExecute("REPLACE INTO character_arpg_vow (guid, slot, vow, switched_at) VALUES (%u, %u, %u, " UI64FMTD ")",
                player->GetGUID().GetCounter(), uint32(slot), vow, now);
        else
            CharacterDatabase.PExecute("DELETE FROM character_arpg_vow WHERE guid = %u AND slot = %u", player->GetGUID().GetCounter(), uint32(slot));
        Reapply(player);
        out = "slot=" + std::to_string(slot + 1) + " vow=" + std::to_string(vow) + " name=" + name;
        Rec(player, "vow set " + out);
        return true;
    }

    static std::string MechText(std::set<std::string> const& m)
    {
        std::string out;
        for (std::string const& x : m)
            out += (out.empty() ? "" : ",") + x;
        return out.empty() ? "-" : out;
    }

    static std::string TaughtText(std::set<uint32> const& t)
    {
        std::string out;
        for (uint32 s : t)
            out += (out.empty() ? "" : ",") + std::to_string(s);
        return out.empty() ? "-" : out;
    }

    std::string DescribeVows(Player* player)
    {
        Sworn const s = SwornOf(player);
        int const slots = Slots(player);
        std::ostringstream o;
        o << "slots=" << slots;
        Applied a;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (int i = 0; i < 2; ++i)
            {
                auto it = g_defs.find(s.vow[size_t(i)]);
                o << " | slot" << (i + 1) << "=" << s.vow[size_t(i)] << ":" << (it != g_defs.end() ? it->second.info.name : std::string("none"))
                  << (i < slots ? "" : " (closed)");
            }
            auto it = g_applied.find(Key(player));
            if (it != g_applied.end())
                a = it->second;
        }
        o << " | lines=";
        bool first = true;
        for (auto const& el : a.lines)
        {
            o << (first ? "" : ",") << Core::EffectName(Core::Effect(el.effect)) << "=" << el.value;
            first = false;
        }
        // Live amounts of the carrier auras actually on the character.
        o << " | auras=";
        first = true;
        for (auto const& w : a.auras)
        {
            Aura* au = player->GetAura(w.first);
            o << (first ? "" : ",") << w.first << ":";
            if (!au)
                o << "missing";
            else
                for (size_t i = 0; i < w.second.size() && i < MAX_SPELL_EFFECTS; ++i)
                {
                    AuraEffect* e = au->GetEffect(uint8(i));
                    o << (i ? "/" : "") << (e ? std::to_string(e->GetAmount()) : std::string("?"));
                }
            first = false;
        }
        o << " | ext_heal=" << a.extHealPct << " | battle_caster=" << (a.battleCaster ? 1 : 0)
          << " | mech=" << MechText(a.mech) << " | tumbler=" << (a.tumbler ? 1 : 0) << " | warden=" << (a.warden ? 1 : 0) << " | taught=" << TaughtText(a.taught) << " | maxhp=" << player->GetMaxHealth();
        return o.str();
    }

    std::vector<std::string> VowWindowData(Player* player)
    {
        auto const& m9 = sArpgConfig.Get().m9;
        Sworn const s = SwornOf(player);
        uint64 const now = uint64(time(nullptr));
        std::vector<std::string> out;
        out.push_back("ARPGO|head|" + std::to_string(Slots(player)) + "|" + std::to_string(s.vow[0]) + "|" + std::to_string(s.vow[1]) +
            "|" + std::to_string(m9.vowMinLevel) + "|" + std::to_string(m9.vowSecondSlotLevel) + "|" + std::to_string(player->GetLevel()) +
            "|" + std::to_string(Core::VowSwitchWait(now, s.switchedAt[0], m9.vowSwitchCooldownS)) +
            "|" + std::to_string(Core::VowSwitchWait(now, s.switchedAt[1], m9.vowSwitchCooldownS)) + "|" + (player->IsInCombat() ? "1" : "0"));
        auto clean = [](std::string t) { for (char& ch : t) if (ch == '|') ch = '/'; return t; };
        for (VowInfo const& v : AllVows())
        {
            if (v.id >= 100)
                continue;
            std::string why;
            bool const ok = VowAllowedFor(player, v, why);
            out.push_back("ARPGO|vow|" + std::to_string(v.id) + "|" + (v.category.empty() ? "general" : v.category) + "|" +
                std::to_string(v.spell) + "|" + (ok ? "1" : "0") + "|" + clean(why) + "|" + clean(v.name) + "|" + clean(v.boon) + "|" +
                clean(v.price));
        }
        out.push_back("ARPGO|end");
        return out;
    }

    std::vector<std::string> VowSummary(Player* player)
    {
        Sworn const s = SwornOf(player);
        int const slots = Slots(player);
        std::vector<std::string> out;
        std::lock_guard<std::mutex> l(g_lock);
        for (int i = 0; i < slots; ++i)
        {
            auto it = g_defs.find(s.vow[size_t(i)]);
            out.push_back(it == g_defs.end() ? "Vow " + std::to_string(i + 1) + ": none"
                : "Vow " + std::to_string(i + 1) + ": " + it->second.info.name + " - " + it->second.info.boon + "; price: " + it->second.info.price);
        }
        return out;
    }
}
