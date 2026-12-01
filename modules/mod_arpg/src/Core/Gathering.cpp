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
}
