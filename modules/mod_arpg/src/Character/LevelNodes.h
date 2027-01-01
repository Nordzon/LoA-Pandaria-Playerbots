// Gathering in upscaled zones (change m63-level-nodes, owner 2026-12-27: "make the zones spawn level-appropriate mining and
// herbalism nodes when players are leveling in an upscaled zone"). Where a zone's monsters are scaled up, herb and ore spots
// become nodes of the highest real player near (up to the zone's scaling cap), and leather / cloth of scaled monsters follow the
// monster's level. Tables arpg_level_node, arpg_level_material; settings Arpg.Nodes.*. A share of the spots stays as it was
// (always the same spots). Lower-skilled players near get their own materials from them (Gathering, DowngradeGatherLoot).
#ifndef ARPG_CHARACTER_LEVELNODES_H
#define ARPG_CHARACTER_LEVELNODES_H

#include "Define.h"

#include <string>

class Creature;
class Player;
struct Loot;

namespace Arpg::Character
{
    void InstallLevelNodes();
    // Startup / .arpg reload: both tables.
    std::string LoadLevelNodes();
    // Leather and cloth of a scaled open-world monster by its level (`level` = the real one of a corpse lowered for skinning).
    void LevelMaterials(::Loot* loot, Player* owner, Creature* source, int level);

    // m83: a herb (kind 1) or ore (kind 2) node for a level, by the same table and weights; 0 = none.
    uint32 NodeForLevel(int kind, int level, uint32 roll);

    // Tests: .arpg nodes list / loot / material
    std::string DescribeLevelNodes(Player* player, float radius);
    std::string LevelNodeLoot(Player* player);
    std::string LevelMaterialTest(Player* player, uint32 itemId);
}

#endif
