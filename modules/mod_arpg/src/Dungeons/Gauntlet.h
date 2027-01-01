// The Gauntlet (change m83-gauntlet, owner 2027-01-01): an emptied Ragefire Chasm where a character fights Superuniques from the
// zones of its level, one after the other (one per row of arpg_gauntlet_spot; the next appears only when the last is dead).
// Opened from the companion or ".gauntlet enter"; the return position and run counts are in character_arpg_gauntlet, a run
// itself lives in memory (a restart ends it and the character goes back to where it came from).
#ifndef ARPG_DUNGEONS_GAUNTLET_H
#define ARPG_DUNGEONS_GAUNTLET_H

#include "Define.h"

#include <string>

class Creature;
class Map;
class Player;

namespace Arpg::Dungeons
{
    std::string LoadGauntletData();
    void InstallGauntlet();

    // This map runs (or is about to run) a Gauntlet. Cheap for every other map.
    bool IsGauntlet(Map* map);
    // The last opponent of a run.
    bool IsGauntletFinale(Creature* creature);
    // Health multiplier for the players inside (Arpg.Gauntlet.PartyHealth).
    float GauntletPartyHealth(Map* map);

    // fresh = false: back into the own (or the group's) unfinished run if there is one, else a new one.
    bool EnterGauntlet(Player* player, bool fresh, std::string& out);
    bool LeaveGauntlet(Player* player, std::string& out);
    // Beaten opponents of the run this character can go back to, -1 = none. `total` = opponents per run.
    int UnfinishedGauntlet(Player* player, int& total);

    // "gauntlet inside=1 step=2 of=10 ..." / one entry per spot: height above the ground, yards to lava, room around it.
    std::string DescribeGauntlet(Player* player);
    std::string DescribeGauntletSpots(Player* player);
    // Tests: puts the character next to spot n (1-based) / has the opponent kill it.
    bool GauntletGo(Player* player, int spot, std::string& out);
    bool GauntletDie(Player* player, std::string& out);
}

#endif
