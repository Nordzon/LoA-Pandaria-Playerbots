#include "Character/ShieldRogue.h"

#include "ArpgConfig.h"
#include "Loot/AffixEffects.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "Item.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <cstdio>
#include <list>

namespace
{
    uint32 const Shiv = 5938, DeadlyPoisonDot = 2818, CombatPotencyEnergy = 35546;

    // Settings snapshot per thread, refreshed each second (the config copy is heavy).
    struct Cfg { bool on = true, skills = true, shiv = true, strike = true; uint32 strikePct = 50, strikeChance = 50, classMask = 8;
                 uint32 stamp = 0; bool init = false; };
    Cfg const& C()
    {
        thread_local Cfg c;
        uint32 const now = getMSTime();
        if (!c.init || getMSTimeDiff(c.stamp, now) > 1000)
        {
            auto const s = sArpgConfig.Get();
            c.on = s.m9.rogueShieldEnabled;
            c.skills = s.m9.rogueShieldSkills;
            c.shiv = s.m9.rogueShieldShiv;
            c.strike = s.m9.rogueShieldStrike;
            c.strikePct = s.m9.rogueShieldStrikePct;
            c.strikeChance = s.m9.rogueShieldStrikeChance;
            c.classMask = s.m9.rogueShieldClassMask;
            c.stamp = now;
            c.init = true;
        }
        return c;
    }

    thread_local bool g_inStrike = false;   // the off-hand hit under way is a shield strike: ShieldStrikePct applies

    bool Style(Player const* p)
    {
        Cfg const& c = C();
        return p && c.on && (p->GetClassMask() & c.classMask) && p->GetShield(true) && p->GetWeaponForAttack(BASE_ATTACK, true)
            && p->CanUseAttackType(BASE_ATTACK);
    }

    float OffhandStandInHook(Player const* p, SpellInfo const* spell)
    {
        if (!Style(p) || (spell && !(spell->Id == Shiv ? C().shiv : C().skills)))
            return 0.0f;
        return g_inStrike ? C().strikePct / 100.0f : 1.0f;
    }

    void MainSwingLandedHook(Player* p, Unit* victim)
    {
        if (g_inStrike || !Style(p) || !C().strike || !p->IsAlive() || !victim->IsAlive() || !roll_chance_i(int(C().strikeChance)))
            return;
        g_inStrike = true;
        p->AttackerStateUpdate(victim, true, OFF_ATTACK);
        g_inStrike = false;
    }

    // Tests read the hits from the event log.
    ArpgHooks::HitDealtFn g_prevHitDealt = nullptr;
    void HitDealtHook(Unit* attacker, Unit* victim, uint32 damage, bool crit, uint32 blocked, SpellInfo const* spell)
    {
        if (g_prevHitDealt)
            g_prevHitDealt(attacker, victim, damage, crit, blocked, spell);
        if (!Arpg::TestEvents::Enabled() || !attacker || attacker->GetTypeId() != TYPEID_PLAYER || !Style(attacker->ToPlayer()))
            return;
        Arpg::TestEvents::Record(attacker->GetGUID().GetCounter(), "rogue hit spell=" + std::to_string(spell ? spell->Id : 0) +
            " strike=" + (g_inStrike ? "1" : "0") + " damage=" + std::to_string(damage));
    }

    class ArpgShieldRoguePlayerScript : public PlayerScript
    {
    public:
        ArpgShieldRoguePlayerScript() : PlayerScript("arpg_shield_rogue") { }

        void OnSpellCast(Player* p, Spell* spell, bool /*skipCheck*/) override
        {
            if (!p || !spell || !Arpg::TestEvents::Enabled())
                return;
            if (spell->GetSpellInfo()->Id == CombatPotencyEnergy)
                Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "rogue combat potency");
            else if (spell->GetSpellInfo()->Id == DeadlyPoisonDot)
                Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "rogue poison");
        }
    };
}

namespace Arpg::Character
{
    void InstallShieldRogue()
    {
        ArpgHooks::OffhandStandIn = &OffhandStandInHook;
        ArpgHooks::MainSwingLanded = &MainSwingLandedHook;
        g_prevHitDealt = ArpgHooks::HitDealt;
        ArpgHooks::HitDealt = &HitDealtHook;
        new ArpgShieldRoguePlayerScript();
    }

    std::string DescribeShieldRogue(Player* p)
    {
        auto const average = [p](WeaponAttackType type)
        {
            float lo = 0, hi = 0;
            p->CalculateMinMaxDamage(type, false, true, lo, hi);
            return (lo + hi) / 2.0;
        };
        double const main = average(BASE_ATTACK), off = average(OFF_ATTACK);
        g_inStrike = true;
        double const strike = average(OFF_ATTACK);
        g_inStrike = false;
        SpellInfo const* shiv = sSpellMgr->GetSpellInfo(Shiv);
        SpellInfo const* mutilate = sSpellMgr->GetSpellInfo(27576);
        char buf[256];
        std::snprintf(buf, sizeof(buf), "shieldrogue style=%u skills=%u shiv=%u strike=%u main=%.1f off=%.1f offpct=%.0f strikepct=%.0f",
            Style(p) ? 1u : 0u, OffhandStandInHook(p, mutilate) > 0 ? 1u : 0u, OffhandStandInHook(p, shiv) > 0 ? 1u : 0u,
            Style(p) && C().strike ? 1u : 0u, main, off, main > 0 ? off * 100 / main : 0, main > 0 ? strike * 100 / main : 0);
        return buf;
    }

    std::string ShieldRogueCastTest(Player* p, uint32_t spell, int times)
    {
        std::list<Unit*> enemies = Arpg::Loot::HostilesNear(p, p, 15.0f);
        if (enemies.empty())
            return "no enemy";
        Unit* target = enemies.front();
        p->SetFacingToObject(target);
        for (int i = 0; i < times && target->IsAlive(); ++i)
        {
            if (spell)
                p->CastSpell(target, spell, true);
            else
                p->AttackerStateUpdate(target, true, BASE_ATTACK);
        }
        return "cast spell=" + std::to_string(spell) + " target=" + std::to_string(target->GetEntry()) +
            " alive=" + (target->IsAlive() ? "1" : "0") + " poisoned=" + (target->HasAura(DeadlyPoisonDot, p->GetGUID()) ? "1" : "0");
    }
}
