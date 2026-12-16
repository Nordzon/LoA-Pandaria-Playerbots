#include "ChampionCamps.h"

#include <cmath>

namespace Arpg::Core
{
    uint64_t CampKey(uint32_t mapId, float x, float y, float size, int mode)
    {
        if (!(size > 1.0f))
            size = 1.0f;
        // Squares are counted from -2^23 so negative coordinates get their own squares; 24 bits each, map on top.
        int64_t const cx = int64_t(std::floor(x / size)) + (int64_t(1) << 23);
        int64_t const cy = int64_t(std::floor(y / size)) + (int64_t(1) << 23);
        // Map ids stay below 2^12 (bits 48-59); the mode sits in bits 61-62.
        return (uint64_t(mode & 3) << 61) | (uint64_t(mapId & 0xFFF) << 48) | ((uint64_t(cx) & 0xFFFFFF) << 24) | (uint64_t(cy) & 0xFFFFFF);
    }

    bool CampWantsChampion(bool hasLiveChampion, uint32_t nowS, uint32_t readyAtS, int eligible, int minEligible)
    {
        return !hasLiveChampion && nowS >= readyAtS && eligible >= (minEligible < 1 ? 1 : minEligible);
    }

    bool SquareAbandoned(uint32_t lastNearS, uint32_t nowS, uint32_t leaveS)
    {
        return nowS > lastNearS && nowS - lastNearS > leaveS;
    }
}
