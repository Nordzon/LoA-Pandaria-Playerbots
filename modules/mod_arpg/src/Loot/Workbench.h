// Workbench (change m11-crafting, owner 2026-11-30): the companion's per-profession bench makes that profession's blank
// bases at the character's 10-level bracket - green, blue (x3 materials + a catalyst), epic from bracket 60 (steep + a Grand
// catalyst) - from the bracket's material (arpg_workbench*, Core/Workbench, Arpg.Workbench.*). The window is ArpgUI's
// Workbench.lua: ".workbench data <skill>" answers with hidden "ARPGW|..." lines, ".workbench craft <skill> <option> <quality>".
#ifndef ARPG_LOOT_WORKBENCH_H
#define ARPG_LOOT_WORKBENCH_H

#include "Define.h"

#include <string>
#include <vector>

class Player;

namespace Arpg::Loot
{
    std::string LoadWorkbench();
    // The window's data: "ARPGW|head|skill|name|skillValue|bracket|needSkill|money", then one
    // "ARPGW|opt|idx|label|q2|q3|q4" per option (1 = craftable kind exists at this bracket), then per quality 2-4
    // "ARPGW|cost|quality|materialItem|count|have|catalystItem|catalystHave|copper" ("ARPGW|end" closes).
    // m11c: bracket = any 10..90 (0 = the character's own); head and cost lines carry extra fields at the end (ownBracket,
    // skill colour, essences held / catalyst count, essence cost).
    std::vector<std::string> WorkbenchData(Player* player, uint32 skill, int bracket = 0);
    // Crafts option `idx` of `skill` at `quality` in `bracket` (0 = own); a skill-up like a recipe of the bracket's colour.
    // out = what happened (the reason on failure).
    bool WorkbenchCraft(Player* player, uint32 skill, uint32 idx, uint32 quality, int bracket, std::string& out);
    bool HasWorkbench(uint32 skill);
    // m24 exotic crafting (Jewelcrafting 755: a gem, Enchanting 333: an enchant on `targetGuid`, an item of the player's).
    // WorkbenchData adds for these two skills: "ARPGW|exocost|material|count|have|copper|rank", one
    // "ARPGW|exo|effectIdx|name|label|valueMin|valueMax|damageMin|damageMax|enchantSlots" per effect and (Enchanting) one
    // "ARPGW|worn|equipSlot|itemGuid|itemId|slotGroup" per worn item.
    bool WorkbenchExotic(Player* player, uint32 skill, int effectIdx, uint32 targetGuid, int bracket, std::string& out);
}

#endif
