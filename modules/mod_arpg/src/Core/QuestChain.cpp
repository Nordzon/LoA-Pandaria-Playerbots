#include "QuestChain.h"

#include <algorithm>

namespace Arpg::Core
{
    int QuestChainRewardLevel(int playerLevel, int zoneMaxLevel)
    {
        int level = zoneMaxLevel > 0 ? std::min(playerLevel, zoneMaxLevel) : playerLevel;
        return std::max(1, level);
    }

    std::vector<ChainSlot> ChainSlotOrder(uint32_t roll, bool hasOffHand)
    {
        std::vector<ChainSlot> all = { ChainSlot::Head, ChainSlot::Neck, ChainSlot::Shoulders, ChainSlot::Back, ChainSlot::Chest,
            ChainSlot::Wrists, ChainSlot::Hands, ChainSlot::Waist, ChainSlot::Legs, ChainSlot::Feet, ChainSlot::Finger,
            ChainSlot::MainHand };
        if (hasOffHand)
            all.push_back(ChainSlot::OffHand);
        std::vector<ChainSlot> out;
        size_t const n = all.size();
        for (size_t i = 0; i < n; ++i)
            out.push_back(all[(roll + i) % n]);
        return out;
    }
}
