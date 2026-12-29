#include "Mechanics.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Arpg::Core
{
    ShapeAnchor AnchorOf(GroundShape s)
    {
        switch (s)
        {
            case GroundShape::Cone:
            case GroundShape::Cones:
            case GroundShape::Starburst:
            case GroundShape::Triangles:
            case GroundShape::Lane:
            case GroundShape::HalfMoon:
                return ShapeAnchor::MobToPlayer;
            case GroundShape::Nova:
            case GroundShape::Cross:
            case GroundShape::DoubleCross:
            case GroundShape::Wall:
                return ShapeAnchor::OnMob;
            // Spiral: on the player (owner 2026-12-06: "the crossed S shape appears on the Superunique, not the player").
            default:
                return ShapeAnchor::OnPlayer;
        }
    }

    float SetBack(GroundShape s)
    {
        return s == GroundShape::Lane || s == GroundShape::HalfMoon || s == GroundShape::Cone ? 2.0f : 0.0f;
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

    void PickFour(uint32_t id, uint32_t salt, uint32_t n, uint32_t out[4])
    {
        out[0] = out[1] = out[2] = out[3] = 0;
        if (n < 2)
            return;
        PickTwo(id, salt, n, out[0], out[1]);
        if (n < 4)
        {
            out[2] = out[1];
            out[3] = out[0];
            if (n == 3)
                out[2] = out[3] = 3 - out[0] - out[1];   // the one not taken by the big pair (0+1+2 = 3)
            return;
        }
        // The small pair: two different picks out of the n - 2 shapes the big pair left.
        uint32_t a = 0, b = 0;
        PickTwo(id, salt * 7u + 5u, n - 2, a, b);
        uint32_t const lo = std::min(out[0], out[1]), hi = std::max(out[0], out[1]);
        auto skip = [&](uint32_t v) { if (v >= lo) ++v; if (v >= hi) ++v; return v; };
        out[2] = skip(a);
        out[3] = skip(b);
    }

    uint32_t MechanicHitMax(uint32_t maxHealth, int pct, bool companion, int companionPct)
    {
        uint64_t d = uint64_t(maxHealth) * uint64_t(std::clamp(pct, 0, 100)) / 100;
        if (companion)
            d = d * uint64_t(std::clamp(companionPct, 0, 100)) / 100;
        return uint32_t(d);
    }

    uint32_t ReducedHit(uint32_t damage, float mult, uint32_t cap)
    {
        double const m = std::clamp(double(mult), 0.0, 2.0);
        uint64_t const d = uint64_t(std::llround(double(damage) * m));
        return uint32_t(std::min<uint64_t>(d, cap));
    }

    void MechanicStep(uint32_t step, bool smallOn, bool& isSmall, int& which)
    {
        if (!smallOn)
        {
            isSmall = false;
            which = int(step % 2);
            return;
        }
        isSmall = (step % 2) == 0;
        which = int((step / 2) % 2);
    }

    int CcReductionPct(uint32_t index, std::vector<int> const& tiers)
    {
        if (tiers.empty())
            return 0;
        return tiers[std::min<size_t>(index, tiers.size() - 1)];
    }

    int32_t CcReducedMs(int32_t ms, int pct, int32_t minMs)
    {
        if (ms <= 0)
            return ms;   // permanent / none: untouched
        int64_t const left = int64_t(ms) * (100 - std::clamp(pct, 0, 100)) / 100;
        return int32_t(std::max<int64_t>(left, std::min<int64_t>(minMs, ms)));
    }

    int PlayerCcPct(PlayerCcWindow& w, uint32_t nowMs, uint32_t windowMs, int pct)
    {
        if (w.open && uint32_t(nowMs - w.startMs) < windowMs)
            return std::clamp(pct, 0, 100);
        w.open = true;
        w.startMs = nowMs;
        return 0;
    }

    std::vector<int> ParsePctList(char const* text)
    {
        std::vector<int> out;
        if (!text)
            return out;
        char const* p = text;
        while (*p)
        {
            char* end = nullptr;
            long v = std::strtol(p, &end, 10);
            if (end != p)
            {
                out.push_back(int(std::clamp<long>(v, 0, 100)));
                p = end;
            }
            else
                ++p;
        }
        return out;
    }
}
