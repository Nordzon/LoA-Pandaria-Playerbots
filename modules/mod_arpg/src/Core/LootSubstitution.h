// Pure: level-appropriate loot with a zone ceiling (SPEC 4.1, owner 2026-11-22, change m2-affix-loot task 4.8).
// No game headers - unit-tested in arpg/unittests.
#ifndef ARPG_CORE_LOOTSUBSTITUTION_H
#define ARPG_CORE_LOOTSUBSTITUTION_H

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace Arpg::Core
{
    struct ZoneLevels
    {
        int minLevel = 0;
        int maxLevel = 0;      // 0 = no ceiling (cities, mixed zones, unknown zones)
    };

    // The level loot is made for: the player's level, capped at the zone's max level + margin. Instances: no ceiling
    // (the dungeon level selector, m5, sets theirs).
    int LootLevel(int playerLevel, ZoneLevels const& zone, int margin, bool inInstance);

    // Swap a drop when its required level is more than `gap` below the loot level (never swap upwards past it).
    bool ShouldSubstitute(int itemRequiredLevel, int lootLevel, int gap);

    struct SubstituteCandidate
    {
        uint32_t itemId = 0;
        int requiredLevel = 0;
        uint32_t mainStat = 0;   // ITEM_MOD id of its Strength / Agility / Intellect line (0 = none)
    };

    // Spec-weighted drops (owner 2026-11-28: "weight towards in-spec drops, but allow a good margin for dropping from other
    // specs of the same base class"): roll 0..99 -> 0 = in spec (specPct), 1 = another spec of the class (classPct), 2 = as dropped.
    int SpecBucket(uint32_t roll0to99, int specPct, int classPct);
    // Armour type a class wears at a level (ITEM_SUBCLASS_ARMOR_*: 1 cloth, 2 leather, 3 mail, 4 plate). Class ids as in the game.
    uint32_t ClassArmorSubclass(int classId, int level);
    // Main stats (ITEM_MOD 3 Agility, 4 Strength, 5 Intellect) the class's specs use.
    std::vector<uint32_t> ClassMainStats(int classId);

    using SubstituteRandFn = std::function<uint32_t(uint32_t n)>;   // uniform in [0, n)

    // m60: the usual (median) item level of a quality at `level`: the closest required level at or below it that has at least
    // `minItems` items. 0 = none.
    int TypicalItemLevel(std::map<int, std::vector<int>> const& itemLevelsByRequired, int level, size_t minItems);

    // m76: is an item level below pct % of the usual one? pct 0 or an unknown usual level = never.
    bool TooWeak(int itemLevel, int typicalItemLevel, int pct);

    // Pick from candidates (same slot/type/quality, chosen by the caller): those whose required level is closest to the
    // loot level without exceeding it; a random one among ties (variety). 0 if none are <= loot level.
    uint32_t PickSubstitute(std::vector<SubstituteCandidate> const& candidates, int lootLevel, SubstituteRandFn const& rand);
}

#endif
