// Dungeon boss skills, soft-boss damage floor, creature spell growth (change m42-boss-skills).
#include "TestHarness.h"
#include "BossSkills.h"

using namespace Arpg::Core;

static bool Close(double a, double b, double tol) { return a > b - tol && a < b + tol; }

TEST(boss_skill_rotation)
{
    CHECK(BossSkillAt(0) == BossSkill::Quick);
    CHECK(BossSkillAt(1) == BossSkill::Slow);
    CHECK(BossSkillAt(2) == BossSkill::Lob);
    CHECK(BossSkillAt(3) == BossSkill::Quick);
}

TEST(boss_original_level_limit)
{
    CHECK(LowLevelBoss(16, 60));
    CHECK(LowLevelBoss(60, 60));
    CHECK(!LowLevelBoss(61, 60));
    CHECK(!LowLevelBoss(16, 0));
    CHECK(!LowLevelBoss(0, 60));
}

TEST(boss_damage_floor)
{
    CHECK(Close(BossDamageFloor(2.0f, 6.0f), 3.0, 0.001));
    CHECK(Close(BossDamageFloor(6.0f, 6.0f), 1.0, 0.001));
    CHECK(Close(BossDamageFloor(16.0f, 6.0f), 1.0, 0.001));   // Deadmines stays as it is
    CHECK(Close(BossDamageFloor(2.0f, 0.0f), 1.0, 0.001));    // off
    CHECK(Close(BossDamageFloor(0.0f, 6.0f), 1.0, 0.001));    // a boss without melee stays without
}

// Lady Anacondra's bolt (20295): ~69.5 base, spell level 20 - grew x100 from 20 to 86 on its own (405,939 on a level 90).
TEST(spell_growth_level_formula)
{
    SpellLevelRule r;
    r.base = 69.5f;
    r.spellLevel = 20;
    r.levelFormula = true;
    CHECK(Close(SpellValueAt(r, 20), 70.4, 1.0));
    CHECK(SpellValueAt(r, 86) > 6900.0);
    CHECK(Close(SpellGrowthUndo(r, 20, 86), 0.00985, 0.0005));
    CHECK(SpellGrowthUndo(r, 86, 20) > 90.0f);                // a dungeon scaled down: the same step the other way
    CHECK(Close(SpellGrowthUndo(r, 20, 20), 1.0, 0.0001));
}

// m59: 63 with the slider at +5; Fireball 9053 (spell level 20) grows by 42% in five levels.
TEST(world_spell_factor)
{
    SpellLevelRule r;
    r.base = 40.0f;
    r.spellLevel = 20;
    r.levelFormula = true;
    CHECK(Close(WorldSpellFactor(60, r, 63, 63, 63, 50), 0.60, 0.001));
    CHECK(UsesLevelFormula(r));
    CHECK(!UsesLevelFormula(SpellLevelRule()));   // a fixed number
    CHECK(Close(WorldSpellFactor(60, r, 60, 63, 68, 50), 0.60 * 0.8395, 0.002));   // half: 1.42 -> 1.19
    CHECK(Close(WorldSpellFactor(60, r, 60, 63, 68, 100), 0.60, 0.001));
    CHECK(Close(WorldSpellFactor(60, r, 60, 63, 68, 0), 0.60 * 0.7047, 0.002));
    CHECK(Close(WorldSpellFactor(100, r, 70, 63, 70, 50), 1.0, 0.001));             // its own level: as dangerous as ever
    CHECK(Close(WorldSpellFactor(100, r, 20, 63, 40, 50), 1.0, 0.001));             // below the victim
}

TEST(spell_growth_per_level_and_plain)
{
    SpellLevelRule r;
    r.base = 30.0f;
    r.perLevel = 1.5f;
    r.baseLevel = 20;
    CHECK(Close(SpellGrowthUndo(r, 20, 40), 0.5, 0.001));
    r.maxLevel = 30;                                          // stops growing at 30
    CHECK(Close(SpellGrowthUndo(r, 20, 40), 30.0 / 45.0, 0.001));
    SpellLevelRule plain;
    plain.base = 100.0f;
    CHECK(Close(SpellGrowthUndo(plain, 20, 90), 1.0, 0.0001));
    plain.base = 0.0f;
    CHECK(Close(SpellGrowthUndo(plain, 20, 90), 1.0, 0.0001));
}
