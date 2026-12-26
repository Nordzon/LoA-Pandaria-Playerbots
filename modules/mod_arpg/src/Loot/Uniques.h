// Uniques (BALANCE §8b, SPEC 4.4, change m3 tasks 2.3/3.6): a Unique is a named power + up to 4 random affixes on a dropped
// base of the Unique's slot (D2-style). The power rolls a tier and two numbers (Core/UniquePower); it shows as the 5th
// tooltip line (client patch row per power, tier and roll step) and the item is named via a random-suffix row.
#ifndef ARPG_LOOT_UNIQUES_H
#define ARPG_LOOT_UNIQUES_H

#include "Core/UniquePower.h"

#include "Define.h"

#include <string>

class Item;
class Player;

namespace Arpg::Loot
{
    struct UniqueRoll
    {
        uint32 uniqueId = 0;
        uint32 powerId = 0;
        int tier = 0;
        Core::RolledPower power;
    };

    // Startup / .arpg reload: arpg_unique_power, arpg_unique_power_tier, arpg_unique + every Unique item instance.
    std::string LoadUniques();

    // Turns `item` (already in the player's bags, affixes rolled with at most 4) into Unique `uniqueId` at `tier`:
    // rolls the power, stores it, sets the power line (slot 12) and the Unique's name. False + message on error.
    bool MakeUnique(Player* player, Item* item, uint32 uniqueId, int tier, std::string& message);

    // The item's Unique roll (uniqueId 0 = not a Unique). Thread-safe.
    UniqueRoll UniqueOf(uint32 itemGuid);

    // The client patch row that shows this roll's power line (slot 12); 0 if the power/tier is unknown or display is off.
    uint32 UniqueDisplayId(UniqueRoll const& roll);

    // An equipped Unique's power with everything the combat code needs.
    struct ActivePower
    {
        uint32 itemGuid = 0;
        uint32 powerId = 0;
        std::string name;
        Core::PowerTrigger trigger = Core::PowerTrigger::ChanceOnHit;
        Core::PowerKind kind = Core::PowerKind::Damage;
        int triggerValue = 0;          // chance % or N
        int magnitude = 0;             // % of Power / % of max health / flat value
        uint32 cooldownMs = 0;
        float radius = 0.0f;
        uint32 maxTargets = 1;
        uint32 schoolMask = 1;
        uint32 spellId = 0;
        uint32 durationMs = 0;         // m52, arpg_unique_power_extra: buff / slow / bleed / meteor flight time
        uint32 value1 = 0;             // m52: what it means depends on the power (buff or slow spell, damage cap, ...)
        uint32 value2 = 0;             // m52: slow %, most stacks
    };
    // False if the item is not a Unique.
    bool PowerFor(uint32 itemGuid, ActivePower& out);

    // One-line description for .arpg loot last / .arpg test unique.
    std::string DescribeUnique(UniqueRoll const& u);

    // m52: a random Unique of the player's class that can sit on this base (slot, weapon type; body armour only of the type
    // the class wears); 0 if none.
    uint32 UniqueForBase(Player* player, uint32 inventoryType, uint32 itemClass, uint32 itemSubClass, uint32 itemLevelReq);
    // The same check for one Unique.
    bool UniqueFitsBase(Player* player, uint32 uniqueId, uint32 inventoryType, uint32 itemClass, uint32 itemSubClass, uint32 itemLevelReq);

    // m52: a Unique for this player and a droppable base for it at `level`: `wanted` when the class can use it, else random ones
    // their class can use. Body armour is the class's type. False if no base exists at that level.
    bool PickUniqueDrop(Player* player, uint32 wanted, int level, uint32& uniqueId, uint32& baseItem);
    // Base item for one Unique at a level and quality (0 = none), class rules for the armour type only (test command).
    uint32 UniqueBase(Player* player, uint32 uniqueId, uint32 quality, int level);
    // Test: the power of `uniqueId` at `tier` with its best roll, without an item (itemGuid = 0xFFF00000 + id).
    bool TestPower(uint32 uniqueId, int tier, ActivePower& out);

    // Slot of a Unique (core InventoryType, armour subclass 0 = any); false if unknown.
    bool UniqueSlot(uint32 uniqueId, uint32& inventoryType, uint32& armorSubclass);
}

#endif
