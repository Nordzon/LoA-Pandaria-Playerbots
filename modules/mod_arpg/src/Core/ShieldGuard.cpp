#include "ShieldGuard.h"
#include "InstanceScale.h"

#include <algorithm>

namespace Arpg::Core
{
    bool IsShieldlessTank(uint32_t specId)
    {
        return specId == 250 || specId == 104 || specId == 268;
    }

    ShieldGuardParts ShieldGuardFor(bool enabled, bool tanks, bool shieldEquipped, uint32_t specId, bool tankStance)
    {
        ShieldGuardParts parts;
        if (!enabled)
            return parts;
        bool const tankSpec = RoleForSpec(specId) == SpecRole::Tank;
        parts.block = shieldEquipped && !tankSpec;
        parts.protect = parts.block || (tanks && (tankSpec ? shieldEquipped || IsShieldlessTank(specId) : tankStance));
        return parts;
    }

    float ShieldGuardBlock(float basePct, float auraPct, float ratingPct)
    {
        return std::clamp(basePct + auraPct + ratingPct, 0.0f, 100.0f);
    }

    int32_t ShieldGuardMagic(int32_t damage, bool physical, float pct)
    {
        if (physical || damage <= 0)
            return damage;
        return int32_t(double(damage) * (100.0 - double(std::clamp(pct, 0.0f, 100.0f))) / 100.0 + 0.5);
    }
}
