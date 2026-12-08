// m22-flight-catchup (owner 2026-12-08: "no 'you have to walk the walk to open the flight paths'"). Learning a flight path
// also learns every flight path of the character's faction on the same continent whose zone starts at a lower level than the
// new path's zone (zone ranges from arpg_zone_levels; zones without a known range are left alone). Applied at login to the
// paths a character already knows. Arpg.Taxi.CatchUp. Core hook ArpgHooks::TaxiNodeLearned (TaxiHandler.cpp).
#ifndef ARPG_WORLD_FLIGHTCATCHUP_H
#define ARPG_WORLD_FLIGHTCATCHUP_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::World
{
    void InstallFlightCatchUp();
    // Adds the lower zones' paths for a path the character knows; returns how many were new. Used by the hook and tests.
    uint32 CatchUpFrom(Player* player, uint32 node);
    // The same for every path the character knows (login).
    uint32 CatchUpAll(Player* player);
    // Tests (.arpg test taxi): forget every path but the starting ones; learn the path of a zone starting nearest `level` on
    // the character's continent as a flight master would. Returns a report line.
    std::string TestReset(Player* player);
    std::string TestLearnAt(Player* player, int level);
}

#endif
