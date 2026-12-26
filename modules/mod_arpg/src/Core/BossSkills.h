// Pure rules for dungeon bosses (change m42-boss-skills, owner 2026-12-23): the skill rotation, the minimum melee damage of
// soft bosses, and creature spells whose own level growth must not be counted on top of the dungeon scaling. Unit-tested.
#ifndef ARPG_CORE_BOSSSKILLS_H
#define ARPG_CORE_BOSSSKILLS_H

#include <cstdint>

namespace Arpg::Core
{
    enum class BossSkill : uint8_t { Quick = 0, Slow = 1, Lob = 2 };

    // quick (interruptible), slow (not interruptible), Lob, repeat.
    BossSkill BossSkillAt(uint32_t step);

    // A boss of original level 1..maxLevel (0 = nobody) gets the skills and the damage floor.
    bool LowLevelBoss(int originalLevel, int maxLevel);

    // Melee factor that lifts a damage multiplier `mod` to `floor`; 1 when it is high enough, unknown (<= 0) or floor is off (0).
    float BossDamageFloor(float mod, float floor);

    // What one spell effect does at a caster level, as SpellEffectInfo::CalcValue works it out for spells without a scaling class.
    struct SpellLevelRule
    {
        float base = 0.0f;           // average base points
        float perLevel = 0.0f;       // RealPointsPerLevel
        int baseLevel = 0;           // first level with the per-level bonus
        int maxLevel = 0;            // last one (0 = no end)
        int spellLevel = 0;
        bool levelFormula = false;   // 0.25 x e^(level x (90 - spellLevel) / 1000)
    };
    double SpellValueAt(SpellLevelRule const& r, int level);

    // Dungeon scaling multiplies a creature spell by (health at the new level / health at the original level): that already is the
    // whole level step. This is the factor that takes the spell's own growth back out (value at original / value at new level).
    float SpellGrowthUndo(SpellLevelRule const& r, int originalLevel, int newLevel);

    // m59 open world: factor on a monster's spell. levelPct = Arpg.Scale.SpellDamagePct at the victim's level; the levels a scaled
    // monster stands above both its own level and the victim count only extraLevelPct % (0-100) of what the spell grows by.
    float WorldSpellFactor(int levelPct, SpellLevelRule const& r, int originalLevel, int victimLevel, int monsterLevel, int extraLevelPct);
    // The spell's damage follows the core's level formula (written for a level 20 caster), it has no number of its own.
    bool UsesLevelFormula(SpellLevelRule const& r);
}

#endif
