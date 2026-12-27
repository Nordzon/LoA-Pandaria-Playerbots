// Loot filter (SPEC 4.7, change m2b tasks 2.2/2.3/2.5): ordered rules per character (character_arpg_lootfilter,
// Core/LootFilter). Applied when a corpse/chest is planned (roll at loot time): Sell = the item leaves the loot and its
// vendor price (affix value included) is paid at once; Leave = the item leaves the loot (v1: the client auto-loots
// whatever the window shows, so "stays on the corpse" needs a core hook - owner to decide); Highlight/Pickup = kept.
// Dismantle (m48) = the item leaves the loot and its Salvaged Essence goes into the bags (mailed if they are full).
// Quest items and Uniques are protected. A character without rules gets the default "quality<=0 -> sell".
#ifndef ARPG_LOOT_LOOTFILTER_H
#define ARPG_LOOT_LOOTFILTER_H

#include "Define.h"

#include <string>
#include <vector>

class Player;
struct Loot;
struct LootItem;

namespace Arpg::Loot
{
    std::vector<std::string> FilterRules(Player* player);
    // Tests: the upgrade check's "item level equipped where this would go" (-1 = empty slot / not gear). Has no side effects
    // (Player::FindEquipSlot unequipped the off-hand when asked about a ranged weapon / staff - 2026-11-30).
    int EquippedItemLevelFor(Player* player, uint32 itemId);
    // Errors in `error`; positions are 1-based in the commands.
    bool AddFilterRule(Player* player, std::string const& text, std::string& error);
    bool RemoveFilterRule(Player* player, int position, std::string& error);
    bool MoveFilterRule(Player* player, int from, int to, std::string& error);
    void ResetFilter(Player* player);              // the default rule only
    int AddFilterPresets(Player* player);          // presets not in the list yet, switched off; returns how many
    bool ToggleFilterRule(Player* player, int position, std::string& error);   // on <-> off

    // Copying (m62): characters with saved rules. The list holds the player's own account; the copy takes any character's name.
    struct FilterSource
    {
        std::string name;
        int classId = 0;
        int rules = 0;
        int enabled = 0;
    };
    std::vector<FilterSource> FilterSources(Player* player);
    // Replaces the player's rules with that character's (order and on/off included). Returns the number of rules, -1 = error.
    int CopyFilter(Player* player, std::string const& fromName, std::string& error);

    // Runs the filter over one loot item (affix count / best tier from its plan). Returns false if the item was taken out
    // of the loot (sold, dismantled or left).
    bool ApplyFilter(Player* player, ::Loot& loot, LootItem& li, int affixCount, int bestTier, bool unique);
}

#endif
