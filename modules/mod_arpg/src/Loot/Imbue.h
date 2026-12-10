// Enchanting Imbue (change m11-crafting, owner 2026-11-30: "Require enchanting and add it as an addition to normal
// enchantment, all 3 actions"). On an affixed item in the bags (not equipped, not a Unique):
//   reroll  a line -> another allowed affix of the same kind, same tier   (Enchanting RerollSkill, essences + Lesser Catalyst)
//   raise   a line -> its tier + 1, up to the level's max tier            (Enchanting RaiseSkill, Greater Catalyst)
//   add     an affix of your choice to a free line, at the level's max tier (Enchanting AddSkill, Grand Catalyst)
// The other lines keep their exact values (AffixRoller::RewriteAffixes). Numbers: Arpg.Imbue.*. Window: ArpgUI Imbue.lua,
// hidden "ARPGI|..." lines (".imbue data", ".imbue options <item>", ".imbue reroll|raise <item> <line>", ".imbue add <item> <affix>").
#ifndef ARPG_LOOT_IMBUE_H
#define ARPG_LOOT_IMBUE_H

#include "Define.h"

#include <string>
#include <vector>

class Player;

namespace Arpg::Loot
{
    enum class ImbueOp { Reroll = 0, Raise = 1, Add = 2 };

    // "ARPGI|head|skill|essences|lesser|greater|grand|needReroll|needRaise|needAdd|essenceCost|maxTier", then per item in the
    // bags "ARPGI|item|guid|itemId|lines|maxLines" and its lines "ARPGI|line|guid|pos|affixId|name|tier|value|unit|kind|code|damage",
    // "ARPGI|end".
    std::vector<std::string> ImbueData(Player* player);
    // Affixes one can add to the item: "ARPGI|opt|guid|affixId|name|kind|code" ... "ARPGI|optend|guid".
    std::vector<std::string> ImbueOptions(Player* player, uint32 itemGuid);
    // arg = the line position (reroll / raise) or the affix id (add). out = result text.
    bool Imbue(Player* player, ImbueOp op, uint32 itemGuid, uint32 arg, std::string& out);
}

#endif
