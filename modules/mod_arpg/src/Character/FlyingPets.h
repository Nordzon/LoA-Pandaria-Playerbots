#pragma once

class Player;

// m47-flying-pets (owner 2026-12-25): Wild Imps and the loot companion are put away while their owner flies and come back on
// landing, like the warlock's demon (which only leaves for a FLYING mount and stays beside a ground mount).
namespace Arpg::Character
{
    // On a flying mount (same rule as Unit::Mount uses for the pet), in a druid flight form, or on a taxi.
    bool IsFlyingAway(Player const* player);
    void InstallFlyingPets();
}