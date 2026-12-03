#include "Character/Vows.h"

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
#include "DatabaseEnv.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "Timer.h"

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
        std::string mechanic;               // a rule change in code (battle_caster)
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
        uint32 lastCheck = 0;
    };

    std::mutex g_lock;
    std::map<uint32, VowDef> g_defs;
    std::set<uint32> g_carriers;                        // every Vow buff spell
    // First slice (before the Vow buffs) held borrowed spells with our amounts; a saved character may still carry them.
    uint32 const LegacyCarriers[] = { 33779, 37075, 43833 };
    std::unordered_map<uint64, Sworn> g_sworn;
    std::unordered_map<uint64, Applied> g_applied;
    std::unordered_map<uint64, uint32> g_lastReminder;   // getMSTime of the companion's last "swear a Vow" line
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
    void Reapply(Player* p)
    {
        if (!p || !p->IsInWorld())
            return;
        Sworn const s = SwornOf(p);
        int const slots = Slots(p);
        std::vector<Arpg::Loot::EffectLine> lines;
        std::map<uint32, std::vector<int32>> auras;
        int32 ext = 0;
        bool battle = false;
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
                ext += it->second.extHealPct;
            }
            old = g_applied[Key(p)];
        }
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
        std::lock_guard<std::mutex> l(g_lock);
        Applied& a = g_applied[Key(p)];
        a.lines = lines;
        a.auras = auras;
        a.extHealPct = ext;
        if (a.battleCaster != battle)
            g_battleCasters += battle ? 1 : -1;
        a.battleCaster = battle;
        a.lastCheck = getMSTime();
    }

    void Forget(Player* p)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_applied.find(Key(p));
        if (it != g_applied.end() && it->second.battleCaster)
            --g_battleCasters;
        g_sworn.erase(Key(p));
        g_applied.erase(Key(p));
        g_lastReminder.erase(Key(p));
    }

    class ArpgVowPlayerScript : public PlayerScript
    {
    public:
        ArpgVowPlayerScript() : PlayerScript("arpg_vows") { }

        void OnLogin(Player* player) override
        {
            Forget(player);
            Reapply(player);   // also takes off carrier auras the save brought back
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

        void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override { Reapply(player); }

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
        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            Remind(player);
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
        }
    };

    // Bloodbound: heals from someone else restore less (own leech, potions and regeneration are the receiver's own).
    class ArpgVowUnitScript : public UnitScript
    {
    public:
        ArpgVowUnitScript() : UnitScript("arpg_vows_unit") { }

        void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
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
            "aura3_spell, aura3_amount, ext_heal_pct, spell, mechanic FROM arpg_vow ORDER BY sort, id"))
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
                if (d.spell)
                    carriers.insert(d.spell);
                defs[d.info.id] = d;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_defs = defs;
        g_carriers = carriers;
        return "vows=" + std::to_string(defs.size());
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

    void InstallVows()
    {
        new ArpgVowPlayerScript();
        new ArpgVowUnitScript();
        ArpgHooks::SwingWhileCasting = &SwingWhileCastingHook;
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
        o << " | ext_heal=" << a.extHealPct << " | battle_caster=" << (a.battleCaster ? 1 : 0) << " | maxhp=" << player->GetMaxHealth();
        return o.str();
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
