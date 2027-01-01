#include "Gauntlet.h"

#include <algorithm>
#include <unordered_set>

namespace Arpg::Core
{
    int GauntletLevelGap(GauntletCandidate const& c, int level)
    {
        int const top = c.maxLevel > 0 ? c.maxLevel : c.minLevel + 9;
        if (level < c.minLevel)
            return c.minLevel - level;
        return level > top ? level - top : 0;
    }

    std::vector<uint32_t> GauntletOpponents(std::vector<GauntletCandidate> const& all, int level, int range, int count,
        std::function<uint32_t(uint32_t n)> const& rand)
    {
        std::vector<GauntletCandidate> pool = all;
        for (size_t i = pool.size(); i > 1; --i)
            std::swap(pool[i - 1], pool[rand(uint32_t(i))]);
        std::stable_sort(pool.begin(), pool.end(), [&](GauntletCandidate const& a, GauntletCandidate const& b)
        {
            return std::max(range, GauntletLevelGap(a, level)) < std::max(range, GauntletLevelGap(b, level));
        });
        std::vector<uint32_t> out;
        std::unordered_set<uint32_t> seen;
        for (GauntletCandidate const& c : pool)
        {
            if (int(out.size()) >= count)
                break;
            if (seen.insert(c.entry).second)
                out.push_back(c.id);
        }
        return out;
    }

    uint32_t GauntletKillXp(uint32_t gain, uint32_t xpForLevel, float capPct, int opponents)
    {
        if (capPct <= 0.0f || opponents <= 0 || !xpForLevel)
            return gain;
        double const cap = double(xpForLevel) * double(capPct) / 100.0 / double(opponents);
        return std::min(gain, std::max<uint32_t>(1, uint32_t(cap)));
    }

    uint32_t GauntletFinishXp(double gotPct, uint32_t xpForLevel, float minPct)
    {
        double const missing = double(minPct) - gotPct;
        return missing > 0.0 ? uint32_t(double(xpForLevel) * missing / 100.0 + 0.5) : 0u;
    }

    int GauntletNodes(int total, int chambers, int step)
    {
        if (total <= 0 || chambers <= 0 || step < 0 || step >= chambers)
            return 0;
        return total / chambers + (step < total % chambers ? 1 : 0);
    }
}
