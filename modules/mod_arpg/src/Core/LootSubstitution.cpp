#include "LootSubstitution.h"

#include <algorithm>

namespace Arpg::Core
{
    int SpecBucket(uint32_t roll, int specPct, int classPct)
    {
        int r = int(roll % 100);
        if (r < specPct)
            return 0;
        if (r < specPct + classPct)
            return 1;
        return 2;
    }

    uint32_t ClassArmorSubclass(int classId, int level)
    {
        bool const forty = level >= 40;
        switch (classId)
        {
            case 1: case 2: case 6: return forty ? 4u : 3u;      // Warrior, Paladin, Death Knight: plate from 40
            case 3: case 7: return forty ? 3u : 2u;              // Hunter, Shaman: mail from 40
            case 4: case 11: case 10: return 2u;                 // Rogue, Druid, Monk: leather
            default: return 1u;                                  // Mage, Priest, Warlock: cloth
        }
    }

    std::vector<uint32_t> ClassMainStats(int classId)
    {
        switch (classId)
        {
            case 1: case 6: return { 4 };                        // Warrior, Death Knight
            case 2: return { 4, 5 };                             // Paladin: Ret / Prot, Holy
            case 3: case 4: return { 3 };                        // Hunter, Rogue
            case 7: case 11: case 10: return { 3, 5 };          // Shaman, Druid, Monk: Agility specs + healers / casters
            default: return { 5 };                               // Mage, Priest, Warlock
        }
    }

    int LootLevel(int playerLevel, ZoneLevels const& zone, int margin, bool inInstance)
    {
        if (playerLevel < 1)
            return 1;
        if (inInstance || zone.maxLevel <= 0)
            return playerLevel;
        return std::max(1, std::min(playerLevel, zone.maxLevel + std::max(0, margin)));
    }

    bool ShouldSubstitute(int itemRequiredLevel, int lootLevel, int gap)
    {
        return lootLevel - itemRequiredLevel > std::max(0, gap);
    }

    int TypicalItemLevel(std::map<int, std::vector<int>> const& itemLevelsByRequired, int level, size_t minItems)
    {
        for (auto it = itemLevelsByRequired.rbegin(); it != itemLevelsByRequired.rend(); ++it)
            if (it->first <= level && !it->second.empty() && it->second.size() >= minItems)
            {
                std::vector<int> v = it->second;
                std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
                return v[v.size() / 2];
            }
        return 0;
    }

    bool TooWeak(int itemLevel, int typicalItemLevel, int pct)
    {
        return pct > 0 && typicalItemLevel > 0 && itemLevel * 100 < typicalItemLevel * pct;
    }

    uint32_t PickSubstitute(std::vector<SubstituteCandidate> const& candidates, int lootLevel, SubstituteRandFn const& rand)
    {
        int best = -1;
        for (SubstituteCandidate const& c : candidates)
            if (c.requiredLevel <= lootLevel && c.requiredLevel > best)
                best = c.requiredLevel;
        if (best < 0)
            return 0;
        std::vector<uint32_t> ties;
        for (SubstituteCandidate const& c : candidates)
            if (c.requiredLevel == best)
                ties.push_back(c.itemId);
        return ties[ties.size() > 1 ? rand(uint32_t(ties.size())) % ties.size() : 0];
    }
}
