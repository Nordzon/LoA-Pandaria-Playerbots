#include "Gathering.h"

namespace Arpg::Core
{
    int32_t SkinningRequired(int32_t l)
    {
        return l < 10 ? 0 :
               l < 20 ? (l - 10) * 10 :
               l < 74 ? l * 5 :
               l < 80 ? (l * 2 - 73) * 5 :
               l < 85 ? l * 5 + 35 :
               l < 88 ? l * 5 + 35 + (l - 84) * 10 :
                        l * 5 + 35 + (l - 85) * 15;
    }

    int32_t SkinnableLevel(int32_t skill, int32_t maxLevel)
    {
        int32_t best = 1;
        for (int32_t l = 1; l <= maxLevel; ++l)
            if (SkinningRequired(l) <= skill)
                best = l;
        return best;
    }

    int PickFallbackNode(std::vector<GatherNode> const& nodes, int32_t skill)
    {
        int best = -1;
        for (int i = 0; i < int(nodes.size()); ++i)
        {
            GatherNode const& n = nodes[size_t(i)];
            if (n.requiredSkill > skill)
                continue;
            if (best < 0)
            {
                best = i;
                continue;
            }
            GatherNode const& b = nodes[size_t(best)];
            if (n.requiredSkill != b.requiredSkill)
            {
                if (n.requiredSkill > b.requiredSkill)
                    best = i;
            }
            else if (n.entry != b.entry && n.entry && b.entry)
            {
                if (n.entry < b.entry)
                    best = i;
            }
            else if (n.spawns > b.spawns)
                best = i;
        }
        return best;
    }

    int NextTierCount(int playerLevel, int minLevel, int countMin, int countMax, uint32_t roll)
    {
        if (playerLevel < minLevel || countMax <= 0)
            return 0;
        int const lo = countMin < 1 ? 1 : countMin;
        int const hi = countMax < lo ? lo : countMax;
        return lo + int(roll % uint32_t(hi - lo + 1));
    }

    int LeatherBracket(int32_t skill)
    {
        static int32_t const from[] = { 0, 100, 150, 200, 250, 300, 375, 425, 500 };
        int b = 0;
        for (int i = 0; i < int(sizeof(from) / sizeof(from[0])); ++i)
            if (skill >= from[i])
                b = i;
        return b;
    }

    int TierFor(std::vector<int> const& tiers, int level)
    {
        int best = 0;
        for (int t : tiers)
            if (t <= level && t > best)
                best = t;
        return best;
    }

    uint32_t SpawnRoll(uint32_t spawnId, uint32_t salt)
    {
        uint32_t h = spawnId * 2654435761u ^ (salt * 0x9E3779B9u);
        h ^= h >> 16; h *= 0x85EBCA6Bu;
        h ^= h >> 13; h *= 0xC2B2AE35u;
        return h ^ (h >> 16);
    }

    int WeightedPick(std::vector<int> const& weights, uint32_t roll)
    {
        uint32_t sum = 0;
        for (int w : weights)
            sum += w > 0 ? uint32_t(w) : 0u;
        if (!sum)
            return -1;
        uint32_t left = roll % sum;
        for (size_t i = 0; i < weights.size(); ++i)
        {
            uint32_t const w = weights[i] > 0 ? uint32_t(weights[i]) : 0u;
            if (left < w)
                return int(i);
            left -= w;
        }
        return -1;
    }
}
