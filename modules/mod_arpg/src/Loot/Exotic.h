// Exotic gems and enchants (change m24-exotic-crafting, owner 2026-12-10): the exotic affix effects (procs, heal procs,
// leech, magic find ...) as Jewelcrafting gems and Enchanting enchants made at the Workbench. A craft rolls a rank from the
// Workbench bracket (arpg_proc_bracket) and a chance + damage (procs, arpg_proc_rank) or a value (other exotics, the
// affix's tier range). Gems: one item per effect (arpg_exotic.gem_item), their roll in item_instance_arpg_gem; socketed, the
// roll moves to item_instance_arpg_socket (hooks in WorldSession::HandleSocketOpcode). Enchants: item_instance_arpg_enchant
// on the permanent enchant slot. Both feed the item's effect lines (AffixRoller::ItemEffectLines).
#ifndef ARPG_LOOT_EXOTIC_H
#define ARPG_LOOT_EXOTIC_H

#include "Loot/AffixRoller.h"

#include "Define.h"

#include <string>
#include <vector>

class Item;
class Player;

namespace Arpg::Loot
{
    struct ExoticDef
    {
        int effectIdx = 0;           // Core::Effect
        std::string effect;          // arpg_affix.effect name
        uint32 gemItem = 0;
        std::string name;            // affix name ("Blazing", "of the Phoenix")
        std::string label;           // Workbench text ("Chance on hit to cast Fire Nova")
        uint32 enchantSlots = 0;     // affix slot bits an exotic enchant may go on
    };

    struct ExoticRoll
    {
        int effectIdx = 0;
        int rank = 0;
        int32 value = 0;             // chance / value, hundredths of a percent
        int32 damage = 0;            // procs: damage % of max(AP, SP) in hundredths; else 0
    };

    // Startup / .arpg reload: arpg_exotic + the character tables into memory (orphans deleted). One-line summary.
    std::string LoadExotic();
    // Every craftable exotic effect, Workbench order.
    std::vector<ExoticDef> ExoticDefs();
    bool ExoticByIdx(int effectIdx, ExoticDef& out);

    // A roll for the effect at a Workbench bracket (10..90). False for an unknown effect.
    bool RollExotic(int effectIdx, int bracket, ExoticRoll& out);
    // Rank of a Workbench bracket and the value / damage windows of that rank for the effect (Workbench window text).
    struct ExoticWindow { int rank = 0; int32 valueMin = 0, valueMax = 0, damageMin = 0, damageMax = 0; };
    ExoticWindow ExoticWindowFor(int effectIdx, int bracket);

    // The socketed gems' and the enchant's effect lines of an item (empty = none). Thread-safe.
    std::vector<EffectLine> ExoticLines(uint32 itemGuid);

    // Jewelcrafting: makes the gem of the effect with `roll` for the player (bags, else mail). Null if it failed.
    Item* MakeExoticGem(Player* player, ExoticRoll const& roll, bool& mailed);
    // Enchanting: puts the exotic enchant on the item (bag or worn). False + reason if the slot does not allow it.
    bool ApplyExoticEnchant(Player* player, Item* item, ExoticRoll const& roll, std::string& why);
    // Whether that effect may be enchanted on the item (arpg_exotic.enchant_slots vs the item's affix slot group).
    bool ExoticEnchantFits(int effectIdx, Item const* item);

    // Tests: low guid of the last exotic gem made for this character (0 = none since the server started).
    uint32 LastExoticGem(Player* player);
    // A gem item's stored roll (false = not an exotic gem / no roll).
    bool GemRoll(uint32 gemItemGuid, ExoticRoll& out);
    // One line per exotic part of an item for tests / tooltips: "socket=<i>:<effect>:r<rank>:<value>:<damage>" ...
    std::string DescribeExotic(Item const* item);

    // Registers the socket hooks (ArpgHooks::SocketGems / SocketGemsDone).
    void InstallExotic();
}

#endif
