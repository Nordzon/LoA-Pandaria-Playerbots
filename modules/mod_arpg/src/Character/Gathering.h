// Less profession grind (owner 2026-11-28: "remove the minimum level for gathering ... give nothing on failed gather, but
// still give skill points" / "increase the raw materials drop about 2-4x"):
//  - Herb, ore and fishing locks can be gathered at any skill (Arpg.Gather.AnySkill): below the requirement it is a failed
//    gather (no loot, the node stays) that still gives the skill-up (ArpgHooks::GatherUnderskilled + Spell::EffectOpenLock;
//    the client's Lock.dbc requirement for these lock types is zeroed by the client patch so the client lets you try).
//  - Trade goods in a real player's loot (corpses, nodes, skinning, chests) come in Arpg.Loot.MaterialMultMin..Max times
//    their count, rolled per stack.
#ifndef ARPG_CHARACTER_GATHERING_H
#define ARPG_CHARACTER_GATHERING_H

#include "Define.h"

#include <string>

class Item;
class Player;
struct Loot;

namespace Arpg::Character
{
    void InstallGathering();
    // Startup / .arpg reload: herb and ore node types (lock skill, loot, how common) for the catch-up.
    std::string LoadGatherNodes();
    // Loot of the node a character of `skillValue` gets instead of `nodeEntry` (0 = none / no need).
    uint32 CatchUpLootId(uint32 nodeEntry, int32 skillValue);
    // m63: called first from the loot-filled hook: leather and cloth of a scaled monster by its level (LevelNodes); skinning above
    // the skill is then brought down by DowngradeGatherLoot.
    void LevelUpMaterials(::Loot* loot, Player* owner);
    // Called from the loot-filled hook: a node or skinning above the gatherer's skill gives materials of their level.
    void DowngradeGatherLoot(::Loot* loot, Player* owner);
    // m25: disenchant loot id for `item` - below its skill requirement the best row the player's Enchanting allows
    // (ArpgHooks::DisenchantLootId; also used by ".arpg test disenchant").
    uint32 DisenchantLootId(Player* player, Item* item, uint32 lootId);
    // Tests: a recipe's yellow / grey skill after the widening ("craftrange yellow=.. grey=..").
    std::string DescribeCraftRange(uint32 yellow, uint32 grey, uint32 spellId = 0);
    // Called from the loot-filled hook (Loot/Substitution) before the loot is planned.
    void MultiplyMaterials(::Loot* loot, Player* owner);
    // m10b (owner 2026-12-01): a gather / skin loot holding a material of arpg_gather_next_tier also gets 1-4 of the next
    // tier's material once the character reaches that tier's level (one tier up only). After MultiplyMaterials.
    void AddNextTier(::Loot* loot, Player* owner);
}

#endif
