// The Uniques' powers beyond "damage on hit" (change m52-unique-batch): on cast, on block, on kill, on potion, on dodging a
// ground skill, on a killing blow; bleeds, extra strikes, heal jumps, corpse bursts, cooldown cuts, damage / haste buffs, pet
// damage, meteors. Numbers: arpg_unique_power, _tier, _extra. The older powers (damage on hit / heal, Ox Guard, Long Road) and
// the list of what a character wears stay in Loot/AffixEffects.
#ifndef ARPG_LOOT_UNIQUEEFFECTS_H
#define ARPG_LOOT_UNIQUEEFFECTS_H

#include "Core/UniquePower.h"

#include <string>

class Player;
class Unit;

namespace Arpg::Loot
{
    void InstallUniqueEffects();

    bool HasUniqueTrigger(Player* player, Core::PowerTrigger trigger);
    // The player stood in a marked area and was out of it when it landed (Monsters/Mechanics).
    void UniqueDodge(Player* player);
    // An ARPG potion was drunk (Loot/Potions).
    void UniquePotion(Player* player);
    // A spell cast finished; target may be null, harmful = a spell against enemies.
    void UniqueCast(Player* player, Unit* target, bool harmful);
    // Tests: running buffs, "near_miss=<pct> hunt=<pct> stacks=<n>".
    std::string DescribeUniqueBuffs(Player* player);
}

#endif
