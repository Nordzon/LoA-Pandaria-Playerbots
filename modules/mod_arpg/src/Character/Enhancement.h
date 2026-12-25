// Enhancement shaman (change m49-enhancement-weapon, owner 2026-12-25): Mental Quickness (30814: spell power = 65% of attack
// power) follows the final weapon damage of both hands (Cruel included) against a normal weapon of the level (a weaker
// weapon counts as a normal one: never below stock), so the elemental
// half (Lightning Bolt, shocks, Flametongue, totems...) grows with the weapon like the strikes. The aura's own amount is
// changed: damage, healing, the character sheet and tooltips all read it. Arpg.Shaman.Weapon*.
#ifndef ARPG_CHARACTER_ENHANCEMENT_H
#define ARPG_CHARACTER_ENHANCEMENT_H

#include <string>

class Player;

namespace Arpg::Character
{
    void InstallEnhancement();
    // .arpg shaman weapon <char>: the factor, its parts and the percentage in force.
    std::string DescribeEnhancementWeapon(Player* player);
}

#endif
