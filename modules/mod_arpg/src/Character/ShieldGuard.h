// Shield Guard (m40-shield-guard, owner 2026-12-23): a non-tank with a shield blocks (also while casting), takes no critical
// hits from monsters and less magic damage from them. Tanks get the last two as well: Protection with its shield, Blood,
// Guardian, Brewmaster and a warlock in Dark Apotheosis without one. Numbers: Arpg.Shield.*.
#ifndef ARPG_CHARACTER_SHIELDGUARD_H
#define ARPG_CHARACTER_SHIELDGUARD_H

#include <string>

class Creature;
class Player;

namespace Arpg::Character
{
    void InstallShieldGuard();
    // For .arpg test shield: the character's state; with a creature also crits / blocks over `rolls` of its swings (rolled with
    // the core's own functions, no damage dealt) and what 1000 fire / physical spell damage from it becomes.
    std::string DescribeShieldGuard(Player* player, Creature* creature, int rolls);
}

#endif
