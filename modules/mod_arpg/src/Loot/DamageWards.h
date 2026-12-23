// "of the Bulwark" / "of Spellbane" (m41-damage-wards, owner 2026-12-23): shields, rings and necks that lower the physical or
// the magic damage their wearer takes. Values: arpg_affix_tier (ids 91-94); the lines of all worn items add up.
#ifndef ARPG_LOOT_DAMAGEWARDS_H
#define ARPG_LOOT_DAMAGEWARDS_H

#include "Define.h"

#include <string>

class Player;
class Unit;

namespace Arpg::Loot
{
    // Registers the damage hooks. After InstallChampions: the Arcane Caster hook sets its damage, ours must come later.
    void InstallDamageWards();
    // What is left of `damage` of that kind on `victim` (unchanged for anything but a player with the affix).
    uint32 AfterWards(Unit* victim, uint32 damage, bool physical);
    // The same as a multiplier (ground skills: Monsters/Mechanics).
    float WardMult(Unit* victim, bool physical);
    // .arpg test ward: totals, and what 1000 damage of each kind becomes in the hooks.
    std::string DescribeWards(Player* player, Unit* attacker);
}

#endif
