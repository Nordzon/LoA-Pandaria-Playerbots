// Dungeon / raid scaling (SPEC 4.6, change m5): replaces AutoBalance's player-count curve with arpg_party_scale x raid tier
// (arpg_raid_tier) x solo role, gives a solo tank/healer more damage, and lets a character pick the level a dungeon runs
// at (character_arpg_dungeon_level). Hooks: ArpgHooks::InstanceScale / InstanceLevel in the core's AutoBalance.
#ifndef ARPG_DUNGEONS_INSTANCESCALING_H
#define ARPG_DUNGEONS_INSTANCESCALING_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Dungeons
{
    std::string LoadInstanceData();
    void InstallInstanceScaling();

    // m83: a 5-man's health for `players` compared with one player (arpg_party_scale).
    float PartyHealthGrowth(int players);

    // Raid tier of a map (0 = not in the ladder).
    int RaidTierOf(uint32 mapId);
    // Chosen level for a dungeon (0 = own level). Setting 0 clears it.
    // The level the player chose for this dungeon (0 = own level); m39: map 0 = every dungeon without its own choice.
    int ChosenLevel(Player* player, uint32 mapId);
    void SetChosenLevel(Player* player, uint32 mapId, int level);
    // "dungeon map=… players=… role=… solo=… chosen_level=… raid_tier=…"
    std::string Describe(Player* player);
}

#endif
