// m26-item-locks (owner 2026-12-10: "a lock toggle with a customizable keybind in a separate add-on ... players have full
// control"): a locked item can still be equipped, socketed, enchanted and imbued, but not sold, destroyed, disenchanted,
// salvaged, mailed, auctioned or traded (ArpgHooks::ItemLocked in the core checks; Salvage skips it here). The lock follows
// the item (item guid, table item_instance_arpg_lock), wherever it is moved or worn. The ArpgLock addon toggles it with
// ".lock <bag> <slot>" and reads the positions with ".lock list".
#ifndef ARPG_LOOT_ITEMLOCKS_H
#define ARPG_LOOT_ITEMLOCKS_H

#include "Define.h"

#include <string>

class Item;
class Player;

namespace Arpg::Loot
{
    void InstallItemLocks();
    // Startup: drops locks of deleted items, loads the rest.
    std::string LoadItemLocks();
    bool IsItemLocked(uint32 itemLow);
    // Locks / unlocks the player's item; false = not the player's item.
    bool SetItemLocked(Player* player, Item* item, bool locked);
    // "ARPGL|list|<bag>:<slot>,..." the positions of the player's locked items in the bags and worn (server bag/slot:
    // bag 255 = worn 0-18 and backpack 23-38, bags 19-22).
    std::string LockListLine(Player* player);
}

#endif
