// Rogue with a shield (change m78-shield-rogue, owner 2026-12-31): the main weapon stands in for the missing off-hand weapon, at
// off-hand damage (half, plus Ambidexterity). Mutilate, Killing Spree and Shuriken Toss keep their off-hand halves, Shiv works, and
// half of the main-hand auto attacks that land add a "shield strike": a real off-hand hit, so poisons, Combat Potency and Shadow Blades
// work off it. Nothing changes with an off-hand weapon. Arpg.Rogue.Shield*.
#ifndef ARPG_CHARACTER_SHIELDROGUE_H
#define ARPG_CHARACTER_SHIELDROGUE_H

#include <cstdint>
#include <string>

class Player;

namespace Arpg::Character
{
    void InstallShieldRogue();
    // .arpg rogue shield <char>: what the main weapon stands in for now, and the average hits.
    std::string DescribeShieldRogue(Player* player);
    // .arpg rogue cast <char> <spell>|swing [n]: at the nearest enemy (spell 0 = main-hand auto attacks).
    std::string ShieldRogueCastTest(Player* player, uint32_t spell, int times);
}

#endif
