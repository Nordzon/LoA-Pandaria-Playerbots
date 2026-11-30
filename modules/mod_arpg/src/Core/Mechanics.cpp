#include "Mechanics.h"

#include <algorithm>

namespace Arpg::Core
{
    ShapeAnchor AnchorOf(GroundShape s)
    {
        switch (s)
        {
            case GroundShape::Cone:
            case GroundShape::Lane:
            case GroundShape::HalfMoon:
                return ShapeAnchor::MobToPlayer;
            case GroundShape::Nova:
            case GroundShape::Cross:
            case GroundShape::Spiral:
                return ShapeAnchor::OnMob;
            default:
                return ShapeAnchor::OnPlayer;
        }
    }

    std::vector<GroundCircle> HitCircles(std::vector<GroundCircle> const& drawn, int pct)
    {
        std::vector<GroundCircle> out = drawn;
        float const f = float(std::clamp(pct, 1, 100)) / 100.0f;
        for (GroundCircle& c : out)
            c.r *= f;
        return out;
    }

    uint32_t MechanicHit(uint32_t hp, int pct, bool companion, int companionPct)
    {
        if (hp <= 1)
            return 0;
        uint64_t d = uint64_t(hp) * uint64_t(std::clamp(pct, 0, 100)) / 100;
        if (companion)
            d = d * uint64_t(std::clamp(companionPct, 0, 100)) / 100;
        return uint32_t(std::min<uint64_t>(d, hp - 1));
    }

    uint32_t CappedStunMs(uint32_t ms, uint32_t capMs)
    {
        return std::min(ms, capMs);
    }

    void PickTwo(uint32_t id, uint32_t salt, uint32_t n, uint32_t& first, uint32_t& second)
    {
        first = second = 0;
        if (n < 2)
            return;
        uint32_t h = id * 2654435761u ^ (salt * 40503u + 0x9e3779b9u);
        h ^= h >> 15;
        h *= 2246822519u;
        h ^= h >> 13;
        first = h % n;
        second = (first + 1 + (h / n) % (n - 1)) % n;   // never equal to first
    }

    uint32_t MechanicCastMs(uint32_t baseMs, int level, int baseLevel, uint32_t stepMs, int stepLevels, uint32_t minMs)
    {
        int const steps = (level > baseLevel && stepLevels > 0) ? (level - baseLevel) / stepLevels : 0;
        int64_t const ms = int64_t(baseMs) - int64_t(steps) * int64_t(stepMs);
        return uint32_t(std::max<int64_t>(ms, int64_t(minMs)));
    }

    float ConeLengthFor(float distance, float minLen, float maxLen)
    {
        return std::clamp(distance / 0.92f, minLen, maxLen);
    }
}
