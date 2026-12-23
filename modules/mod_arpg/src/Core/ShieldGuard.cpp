#include "ShieldGuard.h"
#include "InstanceScale.h"

#include <algorithm>

namespace Arpg::Core
{
    bool ShieldGuardApplies(bool enabled, bool shieldEquipped, uint32_t specId)
    {
        return enabled && shieldEquipped && RoleForSpec(specId) != SpecRole::Tank;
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
