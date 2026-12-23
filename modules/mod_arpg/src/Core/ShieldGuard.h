// Shield Guard (m40-shield-guard, owner 2026-12-23): a shield protects everyone; tanks that use no shield are protected
// without one. Pure rules, no game headers.
#ifndef ARPG_CORE_SHIELDGUARD_H
#define ARPG_CORE_SHIELDGUARD_H

#include <cstdint>

namespace Arpg::Core
{
    struct ShieldGuardParts
    {
        bool protect = false;   // no monster crits, less magic damage
        bool block = false;     // our block chance (never for tank specs: they keep the core's)
    };

    // Blood, Guardian, Brewmaster: tank specs that never use a shield.
    bool IsShieldlessTank(uint32_t specId);
    // specId = MoP specialization id (0 = none yet, counts as damage). tanks = tank specs are protected too.
    // tankStance = a tank by stance, not by spec (warlock in Dark Apotheosis).
    ShieldGuardParts ShieldGuardFor(bool enabled, bool tanks, bool shieldEquipped, uint32_t specId, bool tankStance);
    // Block chance in %, 0-100: our base plus the core's block auras and rating.
    float ShieldGuardBlock(float basePct, float auraPct, float ratingPct);
    // Damage left after the magic reduction (pct clamped to 0-100); physical damage is not changed.
    int32_t ShieldGuardMagic(int32_t damage, bool physical, float pct);
}

#endif
