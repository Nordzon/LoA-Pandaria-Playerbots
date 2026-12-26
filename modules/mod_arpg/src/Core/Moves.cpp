#include "Moves.h"

#include <algorithm>

namespace Arpg::Core
{
    MoveSkill MoveFromName(std::string const& name)
    {
        for (int i = 0; i < MoveSkillCount; ++i)
            if (name == MoveName(MoveSkill(i)))
                return MoveSkill(i);
        return MoveSkill::None;
    }

    char const* MoveName(MoveSkill m)
    {
        switch (m)
        {
            case MoveSkill::Undertow:  return "undertow";
            case MoveSkill::Shockwave: return "shockwave";
            case MoveSkill::Crosswind: return "crosswind";
            case MoveSkill::Displace:  return "displace";
            case MoveSkill::Hook:      return "hook";
            case MoveSkill::Headwind:  return "headwind";
            case MoveSkill::Carousel:  return "carousel";
            case MoveSkill::Trade:     return "trade";
            default: return "none";
        }
    }

    MoveSkill MoveFor(uint32_t id)
    {
        uint32_t h = id * 2654435761u;
        h ^= h >> 15;
        h *= 2246822519u;
        h ^= h >> 13;
        return MoveSkill(h % uint32_t(MoveSkillCount));
    }

    GroundShape MoveShape(MoveSkill m)
    {
        switch (m)
        {
            case MoveSkill::Shockwave: return GroundShape::Nova;
            case MoveSkill::Crosswind: return GroundShape::Checkers;
            case MoveSkill::Displace:  return GroundShape::Meteors;
            case MoveSkill::Hook:      return GroundShape::Lane;
            case MoveSkill::Headwind:  return GroundShape::Wall;
            case MoveSkill::Carousel:  return GroundShape::Cones;
            case MoveSkill::Trade:     return GroundShape::HalfMoon;
            default: return GroundShape::Circle;
        }
    }

    bool MoveCanBeKicked(MoveSkill m)
    {
        return m == MoveSkill::Undertow || m == MoveSkill::Crosswind || m == MoveSkill::Headwind || m == MoveSkill::Carousel;
    }

    bool MoveDue(uint32_t count, uint32_t every)
    {
        return every > 0 && count % every == every - 1;
    }

    uint32_t MoveAtMs(uint32_t castMs, uint32_t reactMs)
    {
        uint32_t const latest = castMs > reactMs ? castMs - reactMs : 0;
        return std::max<uint32_t>(300, std::min(castMs / 2, latest));
    }

    float TradeSize(float size, float distance)
    {
        return std::max(size, 2.0f * (distance + 5.0f));
    }

    float DriftSpeed(float speed, float runSpeed, int maxPct)
    {
        return std::max(0.0f, std::min(speed, runSpeed * float(std::clamp(maxPct, 0, 90)) / 100.0f));
    }
}
