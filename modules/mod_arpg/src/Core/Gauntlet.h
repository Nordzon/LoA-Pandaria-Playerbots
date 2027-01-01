// Pure rules of the Gauntlet (change m83-gauntlet): which Superuniques fit a level and how much XP a run is worth.
// No game headers - unit-tested.
#ifndef ARPG_CORE_GAUNTLET_H
#define ARPG_CORE_GAUNTLET_H

#include <cstdint>
#include <functional>
#include <vector>

namespace Arpg::Core
{
    struct GauntletCandidate
    {
        uint32_t id = 0;       // arpg_superunique.id
        uint32_t entry = 0;    // its creature: one monster can be in several zones' pools
        int minLevel = 0;      // its zone's levels
        int maxLevel = 0;      // 0 = no ceiling known: counts as minLevel + 9
    };

    // Levels between `level` and the zone's range (0 = inside).
    int GauntletLevelGap(GauntletCandidate const& c, int level);

    // `count` different monsters for a character of `level`: at random from the zones within `range` levels of it; when those are
    // too few, the closest other zones fill up. Fewer than `count` only when the whole list is shorter.
    std::vector<uint32_t> GauntletOpponents(std::vector<GauntletCandidate> const& all, int level, int range, int count,
        std::function<uint32_t(uint32_t n)> const& rand);

    // One kill's XP: at most capPct % of the level / opponents (capPct <= 0 = no cap).
    uint32_t GauntletKillXp(uint32_t gain, uint32_t xpForLevel, float capPct, int opponents);

    // The finishing bonus: what is missing to minPct % of the level after `gotPct` % from the kills.
    uint32_t GauntletFinishXp(double gotPct, uint32_t xpForLevel, float minPct);

    // Ore / herb nodes of chamber `step` (0-based) when `total` are spread over `chambers`: the first ones get the odd ones.
    int GauntletNodes(int total, int chambers, int step);
}

#endif
