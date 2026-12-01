// Quest chain rewards - pure rules (change m14-quest-chain-rewards, owner 2026-12-01). No game headers.
#ifndef ARPG_CORE_QUESTCHAIN_H
#define ARPG_CORE_QUESTCHAIN_H

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // The level the chain reward is made for: the player's level, capped at the quest zone's max level (owner: "up to the
    // max level of the zone"); zoneMaxLevel <= 0 = no cap (unknown zone). Never below 1.
    int QuestChainRewardLevel(int playerLevel, int zoneMaxLevel);

    // Gear slots a chain reward can be (one blank each). OffHand only when the player wears something in the off hand.
    enum class ChainSlot { Head, Neck, Shoulders, Back, Chest, Wrists, Hands, Waist, Legs, Feet, Finger, MainHand, OffHand };

    // The slots in the order they are tried for a random roll: the rolled slot first, then the rest (a slot without a blank
    // of that kind is skipped by the caller and the next one taken).
    std::vector<ChainSlot> ChainSlotOrder(uint32_t roll, bool hasOffHand);
}

#endif
