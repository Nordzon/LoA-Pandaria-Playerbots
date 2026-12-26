#include "BossSkills.h"

#include <algorithm>
#include <cmath>

namespace Arpg::Core
{
    BossSkill BossSkillAt(uint32_t step) { return BossSkill(step % 3u); }

    bool LowLevelBoss(int originalLevel, int maxLevel) { return originalLevel > 0 && originalLevel <= maxLevel; }

    float BossDamageFloor(float mod, float floor)
    {
        return mod > 0.0f && floor > mod ? floor / mod : 1.0f;
    }

    double SpellValueAt(SpellLevelRule const& r, int level)
    {
        int l = level;
        if (r.maxLevel > 0)
            l = std::min(l, r.maxLevel);
        double value = double(r.base) + double(std::max(0, l - r.baseLevel)) * double(r.perLevel);
        if (UsesLevelFormula(r))
            value *= 0.25 * std::exp(double(level) * double(90 - r.spellLevel) / 1000.0);
        return value;
    }

    float SpellGrowthUndo(SpellLevelRule const& r, int originalLevel, int newLevel)
    {
        if (originalLevel <= 0 || newLevel <= 0 || originalLevel == newLevel)
            return 1.0f;
        double const from = SpellValueAt(r, originalLevel), to = SpellValueAt(r, newLevel);
        if (from <= 0.0 || to <= 0.0)
            return 1.0f;
        return float(from / to);
    }

    bool UsesLevelFormula(SpellLevelRule const& r)
    {
        return r.levelFormula && r.perLevel == 0.0f && r.spellLevel > 0;
    }

    float WorldSpellFactor(int levelPct, SpellLevelRule const& r, int originalLevel, int victimLevel, int monsterLevel, int extraLevelPct)
    {
        float const level = float(std::max(0, levelPct)) / 100.0f;
        int const from = std::max(originalLevel, victimLevel);
        if (monsterLevel <= from)
            return level;
        float const undo = std::min(1.0f, SpellGrowthUndo(r, from, monsterLevel));
        return level * std::pow(undo, 1.0f - float(std::clamp(extraLevelPct, 0, 100)) / 100.0f);
    }
}
