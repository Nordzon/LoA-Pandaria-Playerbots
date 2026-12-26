// Level-appropriate loot with a zone ceiling (SPEC 4.1, change m2-affix-loot task 4.8): when creature/chest loot is filled,
// a green/blue/epic weapon or armour piece far below the loot level is swapped for the closest same-slot, same-type,
// same-quality item that really drops somewhere (appears in a loot table). The loot window shows the swapped item.
#ifndef ARPG_LOOT_SUBSTITUTION_H
#define ARPG_LOOT_SUBSTITUTION_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Loot
{
    // Startup (world DB loaded): builds the candidate index. Returns a one-line summary.
    std::string LoadSubstitutionIndex();
    // Sets ArpgHooks::LootFilled.
    void InstallSubstitution();

    // ".arpg loot substitute <char> <itemId>": what the item would become for this character here (0 = kept), and why.
    uint32 SubstituteFor(Player* player, uint32 itemId, std::string& why);

    // m60 (owner 2026-12-26, a level 60 resistance belt at 63): the item level a blue usually has at `level`, and what a purple of
    // our own rolls becomes: itself, or the scaled-down epic (blank) when it is weaker than that. 0 = weaker and nothing better.
    int TypicalBlueItemLevel(int level);
    uint32 StrongPurple(Player* player, uint32 itemId);

    // A real, droppable base item for a Unique: given InventoryType (robes count as chest), armour subclass (0 = any) and
    // quality, the candidate whose required level is closest to (not above) `level`. 0 if none.
    uint32 FindBaseItem(uint32 inventoryType, uint32 armorSubclass, uint32 quality, int level, uint32 weaponMask = 0);   // weaponMask: only these weapon subclasses (m52)
}

#endif
