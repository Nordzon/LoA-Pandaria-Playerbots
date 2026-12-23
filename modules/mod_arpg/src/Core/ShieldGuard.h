// Shield Guard (m40-shield-guard, owner 2026-12-23): a shield protects every non-tank. Pure rules, no game headers.
#ifndef ARPG_CORE_SHIELDGUARD_H
#define ARPG_CORE_SHIELDGUARD_H

#include <cstdint>

namespace Arpg::Core
{
    // specId = MoP specialization id (0 = none yet, counts as damage).
    bool ShieldGuardApplies(bool enabled, bool shieldEquipped, uint32_t specId);
    // Block chance in %, 0-100: our base plus the core's block auras and rating.
    float ShieldGuardBlock(float basePct, float auraPct, float ratingPct);
    // Damage left after the magic reduction (pct clamped to 0-100); physical damage is not changed.
    int32_t ShieldGuardMagic(int32_t damage, bool physical, float pct);
}

#endif
