// Workstations and profession tools on the fly (change m11e-workstations, owner 2026-12-03: "add to the pet menu the
// different types of forges ... spawn a forge and remove it after some time of it not being used ... I want to freely craft
// on the fly, no towns"). The companion's Professions page sets up the crafting stations recipes need (spell focus objects:
// forge, anvil, cooking fire, alchemy lab, moonwell, ...; table arpg_station) next to the player; a station goes away after
// Arpg.Stations.IdleSeconds without a craft that needs it. "Profession tools" hands out the tools of the player's
// professions they lack (arpg_profession_tool: hammer, jeweler's kit, rod, inking set, ...).
#ifndef ARPG_LOOT_STATIONS_H
#define ARPG_LOOT_STATIONS_H

#include "Define.h"

#include <string>
#include <utility>
#include <vector>

class Player;

namespace Arpg::Loot
{
    std::string LoadStations();
    void InstallStations();

    // Stations the player's professions use (id, name), in table order; Cooking Fire etc. need the profession too.
    std::vector<std::pair<uint32, std::string>> StationsFor(Player* player);
    // Sets up station `id` next to the player (moves it there if it already stands somewhere). 0 = every station of
    // StationsFor(player). False if none could be placed (why says).
    bool SpawnStation(Player* player, uint32 id, std::string& out);
    // Removes all of the player's stations now. Returns how many.
    int ClearStations(Player* player);
    // "stations=<n> | <id>:<name> entry=<e> dist=<yd> left=<s>s | ..."
    std::string DescribeStations(Player* player);
    // Tests: would spell `spellId` find its spell focus around the player now? "focus=<id> found=<0|1> [entry=<e>]"
    std::string CheckSpellFocus(Player* player, uint32 spellId);

    // Tools of the player's professions they do not carry yet (item ids).
    std::vector<uint32> MissingTools(Player* player);
    // Gives every missing tool (bags, else mail). out = "tools given=<n> [<id>,...]".
    int GiveTools(Player* player, std::string& out);
}

#endif
