#include "Character/Enhancement.h"

#include "ArpgConfig.h"
#include "Character/DeathKnight.h"
#include "Core/AffixEffects.h"
#include "Core/WeaponScaling.h"
#include "Loot/AffixEffects.h"
#include "Loot/AffixRoller.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "Chat.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldSession.h"

#include <algorithm>
#include <cstdio>
#include <list>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    uint32 const MentalQuickness = 30814;
    uint32 const CheckEveryMs = 1000;
    // m50 shield
    uint32 const FlametongueWeapon = 8024, FlametonguePassive = 10400, FlametongueHit = 10444;
    uint32 const MaelstromPassive = 51530, FlameShock = 8050, LavaLash = 60103;
    size_t const MaxBurns = 5;   // attackers burned per update at most

    std::mutex g_lock;
    std::unordered_map<uint32, uint32> g_wait;   // player guid -> ms until the next check (only with the passive)
    std::unordered_map<uint32, int32> g_cruelCopy;                  // player guid -> the main weapon's Cruel applied a second time
    std::unordered_map<uint32, std::vector<ObjectGuid>> g_burns;    // player guid -> attackers whose hits were blocked

    // Settings snapshot per thread, refreshed each second (the config copy is heavy).
    struct Cfg { bool on = true; uint32 strengthPct = 100, floorPct = 100, capPct = 200;
                 bool shield = true, lavaLash = true, flametongue = true; uint32 burnPct = 100, maelstromPct = 180, cruelPct = 100; uint32 stamp = 0; bool init = false; };
    Cfg const& C()
    {
        thread_local Cfg c;
        uint32 const now = getMSTime();
        if (!c.init || getMSTimeDiff(c.stamp, now) > 1000)
        {
            auto const s = sArpgConfig.Get();
            c.on = s.m9.shamanWeaponScaling;
            c.strengthPct = s.m9.shamanWeaponStrengthPct;
            c.floorPct = s.m9.shamanWeaponFloorPct;
            c.capPct = s.m9.shamanWeaponCapPct;
            c.shield = s.m9.shamanShieldEnabled;
            c.lavaLash = s.m9.shamanShieldLavaLash;
            c.flametongue = s.m9.shamanShieldFlametongue;
            c.burnPct = s.m9.shamanShieldBlockBurnPct;
            c.maelstromPct = s.m9.shamanShieldMaelstromPct;
            c.cruelPct = s.m9.shamanShieldCruelPct;
            c.stamp = now;
            c.init = true;
        }
        return c;
    }

    struct Parts { double mainDps = 0, offDps = -1, refDps = 0, ap = 0, weaponPct = 1.0, base = 1.0, factor = 1.0; int stock = 0, pct = 0; };

    Parts Compute(Player* p, SpellInfo const* passive)
    {
        Parts r;
        bool twoHand = false;
        if (Item* mh = p->GetWeaponForAttack(BASE_ATTACK, true))
        {
            r.mainDps = mh->GetTemplate()->DPS;
            twoHand = mh->GetTemplate()->InventoryType == INVTYPE_2HWEAPON;
        }
        if (Item* oh = p->GetWeaponForAttack(OFF_ATTACK, true))
            r.offDps = oh->GetTemplate()->DPS;
        r.ap = p->GetTotalAttackPowerValue(BASE_ATTACK);
        r.refDps = Arpg::Character::WeaponReferenceDps(p->GetLevel(), twoHand);
        r.weaponPct = Arpg::Loot::WeaponDamageMultiplier(p);
        double const dps = Arpg::Core::DualWieldDps(r.mainDps, r.offDps);
        r.base = Arpg::Core::WeaponFactor(dps, twoHand, r.ap, r.refDps, 1.0, 0, 1000);
        r.stock = passive ? int(passive->Effects[EFFECT_0].CalcValue(p)) : 0;
        Cfg const& c = C();
        r.factor = std::max(r.base, c.floorPct / 100.0) * r.weaponPct;
        r.pct = c.on ? Arpg::Core::WeaponSpellPowerPct(r.stock, r.base, r.weaponPct, c.strengthPct, c.floorPct, c.capPct) : r.stock;
        return r;
    }

    // ---- m50: with a shield ------------------------------------------------------------------------------------------
    bool ShieldStyle(Player const* p)
    {
        return p && p->HasAura(MentalQuickness) && p->GetShield(true) && C().shield;
    }

    bool ShieldFlametongue(Player const* p)
    {
        return ShieldStyle(p) && C().flametongue && p->HasSpell(FlametongueWeapon);
    }

    uint32 LavaLashNoOffhandHook(Player const* p)
    {
        return (C().lavaLash ? 1u : 0u) | (ShieldFlametongue(p) ? 2u : 0u);
    }

    float ProcPpmFactorHook(Unit const* unit, SpellInfo const* proc)
    {
        if (!proc || proc->Id != MaelstromPassive || !unit || unit->GetTypeId() != TYPEID_PLAYER || !ShieldStyle(unit->ToPlayer()))
            return 1.0f;
        return C().maelstromPct / 100.0f;
    }

    // The shield's Flametongue passive (+7% magic damage) is the one without a cast item; a weapon's own one makes it needless.
    void UpdateFlametongue(Player* p, bool want)
    {
        bool ours = false, weapon = false;
        for (auto const& a : p->GetOwnedAuras())
            if (a.first == FlametonguePassive)
                (a.second->GetCastItemGUID() ? weapon : ours) = true;
        want = want && !weapon;
        if (want && !ours)
            p->AddAura(FlametonguePassive, p);
        else if (!want && ours)
        {
            for (auto it = p->GetOwnedAuras().begin(); it != p->GetOwnedAuras().end(); ++it)
                if (it->first == FlametonguePassive && !it->second->GetCastItemGUID())
                {
                    p->RemoveOwnedAura(it);
                    break;
                }
        }
    }

    // The main weapon's Cruel counts a second time, in place of the off-hand weapon's (a shield cannot roll it).
    void UpdateCruelCopy(Player* p, bool want)
    {
        int32 value = 0;
        Item* mh = want ? p->GetWeaponForAttack(BASE_ATTACK, true) : nullptr;
        if (mh && C().cruelPct)
            for (Arpg::Loot::EffectLine const& el : Arpg::Loot::ItemEffectLines(mh->GetGUID().GetCounter()))
                if (Arpg::Core::Effect(el.effect) == Arpg::Core::Effect::WeaponDmgPct && el.value > 0)
                    value += int32(el.value * int64(C().cruelPct) / 100);
        int32 old = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            int32& have = g_cruelCopy[p->GetGUID().GetCounter()];
            old = have;
            have = value;
        }
        if (old == value)
            return;
        int const effect = int(Arpg::Core::Effect::WeaponDmgPct);
        if (old)
            Arpg::Loot::ApplyEffectLines(p, { Arpg::Loot::EffectLine{ effect, old, 0 } }, false);
        if (value)
            Arpg::Loot::ApplyEffectLines(p, { Arpg::Loot::EffectLine{ effect, value, 0 } }, true);
    }

    ArpgHooks::HitDealtFn g_prevHitDealt = nullptr;
    // A blocked swing: the attacker burns at the player's next update (not in the middle of the monster's hit).
    void HitDealtHook(Unit* attacker, Unit* victim, uint32 damage, bool crit, uint32 blocked, SpellInfo const* spell)
    {
        if (g_prevHitDealt)
            g_prevHitDealt(attacker, victim, damage, crit, blocked, spell);
        if (!attacker || !victim || victim->GetTypeId() != TYPEID_PLAYER || attacker == victim || Arpg::Loot::InOurDamage())
            return;
        Player* p = victim->ToPlayer();
        if (!p->HasAura(MentalQuickness) || (!blocked && !sArpgConfig.Get().forceProcs) || !C().burnPct || !ShieldFlametongue(p))
            return;
        std::lock_guard<std::mutex> l(g_lock);
        std::vector<ObjectGuid>& q = g_burns[p->GetGUID().GetCounter()];
        if (q.size() < MaxBurns)
            q.push_back(attacker->GetGUID());
    }

    // The same amount as a Flametongue weapon hit (spell_sha_flametongue_weapon) at the main weapon's speed.
    void RunBurns(Player* p)
    {
        std::vector<ObjectGuid> q;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_burns.find(p->GetGUID().GetCounter());
            if (it == g_burns.end() || it->second.empty())
                return;
            q.swap(it->second);
        }
        SpellInfo const* passive = sSpellMgr->GetSpellInfo(FlametonguePassive);
        if (!p->IsAlive() || !passive)
            return;
        double const speed = p->GetAttackTime(BASE_ATTACK) / 1000.0;
        double const perSecond = passive->Effects[EFFECT_0].CalcValue(p) / 100.0 +
            p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE) * 0.0384;
        int32 const dmg = std::max(1, int32(perSecond * speed * C().burnPct / 100.0));
        for (ObjectGuid const& guid : q)
            if (Unit* u = ObjectAccessor::GetUnit(*p, guid))
                if (u->IsAlive() && p->IsValidAttackTarget(u))
                {
                    p->CastCustomSpell(FlametongueHit, SPELLVALUE_BASE_POINT0, dmg, u, true);
                    Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "shield flametongue burn=" + std::to_string(dmg));
                }
    }

    class ArpgEnhancementPlayerScript : public PlayerScript
    {
    public:
        ArpgEnhancementPlayerScript() : PlayerScript("arpg_enhancement") { }

        void OnUpdate(Player* p, uint32 diff) override
        {
            if (!p->IsInWorld())
                return;
            AuraEffect* eff = p->GetAuraEffect(MentalQuickness, EFFECT_0);
            if (!eff)
            {
                bool had = false;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    had = g_wait.erase(p->GetGUID().GetCounter()) > 0;
                }
                if (had)   // respecialized: the shield extras go too
                {
                    UpdateFlametongue(p, false);
                    UpdateCruelCopy(p, false);
                }
                return;
            }
            RunBurns(p);
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& wait = g_wait[p->GetGUID().GetCounter()];
                if (wait > diff)
                {
                    wait -= diff;
                    return;
                }
                wait = CheckEveryMs;
            }
            UpdateFlametongue(p, ShieldFlametongue(p));
            UpdateCruelCopy(p, ShieldStyle(p));
            int const pct = Compute(p, eff->GetSpellInfo()).pct;
            if (pct != eff->GetAmount())
                eff->ChangeAmount(float(pct));
        }

        // Flametongue cast while the shield already carries it (owner 2026-12-27: "just inform and that's all"): the cast goes
        // through, the player is told that the main hand is free for something else.
        void OnSpellCast(Player* p, Spell* spell, bool /*skipCheck*/) override
        {
            if (!p || !spell || spell->GetSpellInfo()->Id != FlametongueWeapon || !ShieldFlametongue(p))
                return;
            p->GetSession()->SendNotification("Your shield carries Flametongue automatically");
            ChatHandler(p->GetSession()).SendSysMessage("|cffff8800Your shield carries Flametongue automatically.|r "
                "Your main hand is free for any weapon imbue, such as Windfury.");
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "shield flametongue notice");
        }

        void OnLogout(Player* p) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_wait.erase(p->GetGUID().GetCounter());
            g_cruelCopy.erase(p->GetGUID().GetCounter());
            g_burns.erase(p->GetGUID().GetCounter());
        }
    };
}

namespace Arpg::Character
{
    void InstallEnhancement()
    {
        ArpgHooks::LavaLashNoOffhand = &LavaLashNoOffhandHook;
        ArpgHooks::ProcPpmFactor = &ProcPpmFactorHook;
        g_prevHitDealt = ArpgHooks::HitDealt;   // the Vows' hook keeps running
        ArpgHooks::HitDealt = &HitDealtHook;
        new ArpgEnhancementPlayerScript();
    }

    std::string DescribeEnhancementWeapon(Player* player)
    {
        AuraEffect* eff = player->GetAuraEffect(MentalQuickness, EFFECT_0);
        Parts const r = Compute(player, eff ? eff->GetSpellInfo() : nullptr);
        char buf[320];
        std::snprintf(buf, sizeof(buf), "shamanweapon on=%u passive=%u level=%u main=%.1f off=%.1f ap=%.0f ref=%.1f base=%.3f "
            "weaponpct=%.2f factor=%.3f stock=%d want=%d now=%d sp=%d sheet=%d", C().on ? 1u : 0u, eff ? 1u : 0u, uint32(player->GetLevel()),
            r.mainDps, r.offDps < 0 ? 0.0 : r.offDps, r.ap, r.refDps, r.base, r.weaponPct, r.factor, r.stock, r.pct,
            eff ? eff->GetAmount() : 0, player->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE),
            int(player->GetFloatValue(PLAYER_FIELD_OVERRIDE_SPELL_POWER_BY_AP_PERCENT)));
        return buf;
    }

    std::string DescribeShieldShaman(Player* p)
    {
        int32 copy = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_cruelCopy.find(p->GetGUID().GetCounter());
            copy = it != g_cruelCopy.end() ? it->second : 0;
        }
        int passives = 0;
        for (auto const& a : p->GetOwnedAuras())
            passives += a.first == FlametonguePassive ? 1 : 0;
        char buf[256];
        std::snprintf(buf, sizeof(buf), "shieldshaman on=%u style=%u lavalash=%u ftpassive=%d firepct=%.3f maelstrom=%.1f cruelcopy=%d weaponpct=%.3f",
            C().shield ? 1u : 0u, ShieldStyle(p) ? 1u : 0u, LavaLashNoOffhandHook(p), passives,
            p->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_FIRE),
            p->GetPPMProcChance(2600, 10.0f, sSpellMgr->GetSpellInfo(MaelstromPassive)), copy,
            Arpg::Loot::WeaponDamageMultiplier(p));
        return buf;
    }

    std::string FlametongueCastTest(Player* p)
    {
        Item* weapon = p->GetWeaponForAttack(BASE_ATTACK, true);
        SpellInfo const* info = sSpellMgr->GetSpellInfo(FlametongueWeapon);
        if (!weapon || !info)
            return "no main hand weapon";
        auto const wipe = [p, weapon]()
        {
            p->ApplyEnchantment(weapon, TEMP_ENCHANTMENT_SLOT, false);
            weapon->ClearEnchantment(TEMP_ENCHANTMENT_SLOT);
        };
        wipe();
        SpellCastTargets targets;
        targets.SetItemTarget(weapon);
        p->CastSpell(targets, info, nullptr, TRIGGERED_FULL_MASK);
        uint32 const enchant = weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT);
        wipe();   // the other checks of the test want a bare weapon
        return "flametongue cast mainhand_enchant=" + std::to_string(enchant);
    }

    std::string LavaLashTest(Player* p, bool cast)
    {
        std::list<Unit*> enemies = Arpg::Loot::HostilesNear(p, p, 15.0f);
        std::string out;
        if (cast && !enemies.empty())
        {
            Unit* target = enemies.front();
            p->AddAura(FlameShock, target);
            p->CastSpell(target, LavaLash, true);
            out = "cast target=" + std::to_string(target->GetEntry()) + " ";
        }
        int burning = 0;
        for (Unit* u : enemies)
            burning += u->HasAura(FlameShock, p->GetGUID()) ? 1 : 0;
        return out + "enemies=" + std::to_string(enemies.size()) + " burning=" + std::to_string(burning);
    }
}
