#include "Loot/DamageWards.h"

#include "Loot/AffixEffects.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <cstdio>

namespace
{
    bool IsPhysical(uint32 schoolMask) { return (schoolMask & SPELL_SCHOOL_MASK_NORMAL) != 0; }

    int32 WardOf(Unit* victim, bool physical)   // hundredths of a percent
    {
        Player* p = victim ? victim->ToPlayer() : nullptr;
        return p ? Arpg::Loot::EffectTotal(p, Arpg::Core::WardEffect(physical)) : 0;
    }

    void WardSpell(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell)
    {
        // Heal-over-time ticks come through the periodic hook too: only harmful spells count. Self damage is a price, not a hit.
        if (damage <= 0 || !attacker || attacker == target || !spell || spell->IsPositive())
            return;
        damage = int32(Arpg::Loot::AfterWards(target, uint32(damage), IsPhysical(spell->GetSchoolMask())));
    }

    void WardMelee(Unit* target, Unit* attacker, uint32& damage)
    {
        if (attacker && attacker != target)
            damage = Arpg::Loot::AfterWards(target, damage, IsPhysical(attacker->GetMeleeDamageSchoolMask()));
    }

    class ArpgDamageWardsScript : public UnitScript
    {
    public:
        ArpgDamageWardsScript() : UnitScript("arpg_damage_wards") { }

        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
        {
            WardMelee(target, attacker, damage);
        }

        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            WardSpell(target, attacker, damage, spell);
        }

        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            WardSpell(target, attacker, damage, spell);
        }
    };
}

namespace Arpg::Loot
{
    void InstallDamageWards()
    {
        new ArpgDamageWardsScript();
    }

    uint32 AfterWards(Unit* victim, uint32 damage, bool physical)
    {
        int32 const ward = damage ? WardOf(victim, physical) : 0;
        if (ward <= 0)
            return damage;
        uint32 const left = Core::AfterWard(damage, ward);
        if (Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(victim->GetGUID().GetCounter(), std::string("fx ward ") + (physical ? "physical" : "magic") +
                " " + std::to_string(damage) + "->" + std::to_string(left));
        return left;
    }

    float WardMult(Unit* victim, bool physical)
    {
        return 1.0f - float(WardOf(victim, physical)) / 10000.0f;
    }

    std::string DescribeWards(Player* p, Unit* attacker)
    {
        uint32 melee = 1000;
        WardMelee(p, attacker, melee);
        auto spell = [&](Unit* from, uint32 id) { int32 d = 1000; WardSpell(p, from, d, sSpellMgr->GetSpellInfo(id)); return d; };
        char buf[240];
        std::snprintf(buf, sizeof(buf), "ward physical=%d magic=%d melee1000=%u phys1000=%d fire1000=%d self1000=%d hot1000=%d mechanic=%.3f",
            WardOf(p, true), WardOf(p, false), melee,
            spell(attacker, 78),            // Heroic Strike
            spell(attacker, 133),           // Fireball
            spell(p, 133),
            spell(attacker, 774),           // Rejuvenation
            WardMult(p, true));
        return buf;
    }
}
