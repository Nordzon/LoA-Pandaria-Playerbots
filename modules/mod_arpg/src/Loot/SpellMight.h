// Malefic (m69-malefic, owner 2026-12-28): the casters' Cruel. "+X% spell damage and healing" from the main and off hand: magic
// spells, their damage over time, class heals and the character's demons / pets / totems. Weapon strikes belong to Cruel.
#ifndef ARPG_LOOT_SPELLMIGHT_H
#define ARPG_LOOT_SPELLMIGHT_H

#include <string>

class Player;
class Unit;

namespace Arpg::Loot
{
    // Before InstallAffixEffects: leech and procs see the raised damage.
    void InstallSpellMight();
    // Client spell tooltips: keeps the magic schools' damage % and healing % fields at the current total.
    void UpdateSpellMightFields(Player* player);
    // The hooks on a 1000 point hit of each kind against `target` (tests).
    std::string DescribeSpellMight(Player* player, Unit* target);
}

#endif
