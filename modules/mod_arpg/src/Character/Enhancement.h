// Enhancement shaman (change m49-enhancement-weapon, owner 2026-12-25): Mental Quickness (30814: spell power = 65% of attack
// power) follows the final weapon damage of both hands (Cruel included) against a normal weapon of the level (a weaker
// weapon counts as a normal one: never below stock), so the elemental
// half (Lightning Bolt, shocks, Flametongue, totems...) grows with the weapon like the strikes. The aura's own amount is
// changed: damage, healing, the character sheet and tooltips all read it. Arpg.Shaman.Weapon*.
// With a shield (m50-shield-shaman): Lava Lash keeps its Flame Shock spread and bonuses on the main hand, the shield counts as
// carrying Flametongue (+7% magic damage, a block burns the attacker), Maelstrom Weapon procs more often. Arpg.Shaman.Shield*.
// (m69: the main weapon's Cruel no longer counts twice, a shield rolls its own.)
#ifndef ARPG_CHARACTER_ENHANCEMENT_H
#define ARPG_CHARACTER_ENHANCEMENT_H

#include <string>

class Player;

namespace Arpg::Character
{
    void InstallEnhancement();
    // .arpg shaman weapon <char>: the factor, its parts and the percentage in force.
    std::string DescribeEnhancementWeapon(Player* player);
    // .arpg shaman shield <char>: what the shield gives now.
    std::string DescribeShieldShaman(Player* player);
    // .arpg shaman lavalash <char> [count]: Flame Shock + Lava Lash on the nearest enemy (count: only counts who burns).
    std::string LavaLashTest(Player* player, bool cast);
    // .arpg shaman flametongue <char>: casts Flametongue Weapon on the main hand (with a shield: the notice).
    std::string FlametongueCastTest(Player* player);
}

#endif
