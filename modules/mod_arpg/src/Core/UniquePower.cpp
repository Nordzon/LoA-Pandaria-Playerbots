#include "UniquePower.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace Arpg::Core
{
    namespace
    {
        int RollStep(int lo, int hi, int step, double r)
        {
            if (hi < lo)
                std::swap(lo, hi);
            int steps = (hi - lo) / step;                  // number of steps above lo
            int k = std::min(steps, int(r * double(steps + 1)));
            return lo + k * step;
        }
    }

    RolledPower RollPower(PowerTierRange const& range, PowerTrigger trigger, PowerRandFn const& rand)
    {
        RolledPower out;
        double r1 = rand(), r2 = rand();
        out.trigger = RollStep(range.triggerMin, range.triggerMax, 1, r1);
        out.magnitude = RollStep(range.magnitudeMin, range.magnitudeMax, 5, r2);
        // Every Nth hit: a lower N is better, so flip the roll (best roll = triggerMin).
        if (trigger == PowerTrigger::EveryNthHit)
            out.trigger = range.triggerMin + range.triggerMax - out.trigger;
        int bestTrigger = trigger == PowerTrigger::EveryNthHit ? std::min(range.triggerMin, range.triggerMax)
                                                               : std::max(range.triggerMin, range.triggerMax);
        int bestMagnitude = RollStep(range.magnitudeMin, range.magnitudeMax, 5, 0.999999);
        out.perfect = out.trigger == bestTrigger && out.magnitude == bestMagnitude;
        return out;
    }

    uint32_t PowerStat(uint32_t attackPower, uint32_t spellPower)
    {
        return std::max(attackPower, spellPower);
    }

    uint32_t PowerAmount(PowerKind kind, int magnitudePct, uint32_t power, uint32_t maxHealth)
    {
        if (magnitudePct <= 0)
            return 0;
        uint64_t base = kind == PowerKind::HealAbsorb ? maxHealth : power;
        return uint32_t(base * uint64_t(magnitudePct) / 100u);
    }

    uint32_t ClassWeaponMask(int classId)
    {
        // ITEM_SUBCLASS_WEAPON_*: 0 axe, 1 two-hand axe, 2 bow, 3 gun, 4 mace, 5 two-hand mace, 6 polearm, 7 sword,
        // 8 two-hand sword, 10 staff, 13 fist, 15 dagger, 18 crossbow, 19 wand.
        auto mask = [](std::initializer_list<int> subs) { uint32_t m = 0; for (int s : subs) m |= 1u << s; return m; };
        switch (classId)
        {
            case 1: return mask({ 0, 1, 4, 5, 6, 7, 8, 10, 13, 15 });   // Warrior
            case 2: case 6: return mask({ 0, 1, 4, 5, 6, 7, 8 });       // Paladin, Death Knight
            case 3: return mask({ 2, 3, 18 });                          // Hunter
            case 4: return mask({ 0, 4, 7, 13, 15 });                   // Rogue
            case 5: return mask({ 4, 10, 15, 19 });                     // Priest
            case 7: return mask({ 0, 1, 4, 5, 10, 13, 15 });            // Shaman
            case 8: case 9: return mask({ 7, 10, 15, 19 });             // Mage, Warlock
            case 10: return mask({ 0, 4, 6, 7, 10, 13 });               // Monk
            case 11: return mask({ 4, 5, 6, 10, 13, 15 });              // Druid
            default: return 0;
        }
    }

    bool UniqueFitsClass(int classId, uint32_t classMask, uint32_t weaponMask)
    {
        if (classId < 1 || classId > 11 || !(classMask & (1u << (classId - 1))))
            return false;
        return !weaponMask || (weaponMask & ClassWeaponMask(classId));
    }

    bool PowerReady(uint32_t now, uint32_t readyAt)
    {
        return readyAt == 0 || int32_t(now - readyAt) >= 0;
    }
}
