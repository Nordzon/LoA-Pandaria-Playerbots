// Gathering catch-up (owner 2026-11-28: "mining thorium with 1 skill will grant copper instead"). Pure logic, unit-tested.
#ifndef ARPG_CORE_GATHERING_H
#define ARPG_CORE_GATHERING_H

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // Skinning skill a creature of this level needs (the core's Spell::CheckCast formula).
    int32_t SkinningRequired(int32_t creatureLevel);

    struct GatherNode
    {
        int32_t requiredSkill = 0;
        uint32_t spawns = 0;   // how common the node is
        uint32_t entry = 0;    // gameobject entry: older content has lower ids
    };

    // The node a character of `skill` gets the loot of: the highest requirement <= skill; ties: the oldest node type (lower
    // entry - Ghost Iron shares Copper's lock, 2026-11-29), then the most common one. -1 if none.
    int PickFallbackNode(std::vector<GatherNode> const& nodes, int32_t skill);

    // Highest creature level a skinning skill may skin (inverse of SkinningRequired; 1 at least).
    int32_t SkinnableLevel(int32_t skill, int32_t maxLevel = 100);

    // Leather for a skinning skill (index into the bracket list: 0 Light, 1 Medium, 2 Heavy, 3 Thick, 4 Rugged, 5 Knothide,
    // 6 Borean, 7 Savage, 8 Exotic).
    int LeatherBracket(int32_t skill);

    // m63-level-nodes: the highest tier level <= `level` (0 = none). `tiers` need not be sorted.
    int TierFor(std::vector<int> const& tiers, int level);
    // m63: a well-mixed number per spawn, so a spot keeps its choice (`salt`: independent choices for one spawn).
    uint32_t SpawnRoll(uint32_t spawnId, uint32_t salt);
    // m63: index of the weighted pick (-1 = no weight at all).
    int WeightedPick(std::vector<int> const& weights, uint32_t roll);

    // Next-tier bonus (m10b-gather-next-tier, owner 2026-12-01): how many of the next tier's material a gather / skin loot
    // gets - 0 below the tier's level, else countMin + roll % (countMax - countMin + 1).
    int NextTierCount(int playerLevel, int minLevel, int countMin, int countMax, uint32_t roll);
}

#endif
