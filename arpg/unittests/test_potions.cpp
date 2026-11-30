// ARPG potions (change m3b-potions): % heals, resource rules, tier pick, kind pick.
#include "TestHarness.h"
#include "Potions.h"

using namespace Arpg::Core;

TEST(potion_heal_is_pct_of_max_health)
{
    CHECK_EQ(PotionHeal(400000, 10), 40000u);   // tier 1 at level 90
    CHECK_EQ(PotionHeal(1000, 20), 200u);       // tier 6 at level 10
    CHECK_EQ(PotionHeal(5, 10), 1u);            // at least 1
}

TEST(potion_resources_every_class_gets_something)
{
    CHECK_EQ(PotionResource(Resource::Mana, 100000, 16), 16000u);
    CHECK_EQ(PotionResource(Resource::Energy, 100, 16), 8u);      // half the %
    CHECK_EQ(PotionResource(Resource::Focus, 100, 16), 8u);
    CHECK_EQ(PotionResource(Resource::Rage, 1000, 16), 160u);     // rage is stored x10: 16 rage
    CHECK_EQ(PotionResource(Resource::RunicPower, 1000, 16), 160u);
    CHECK_EQ(PotionResource(Resource::Other, 100, 16), 0u);
    CHECK_EQ(PotionResource(Resource::Mana, 0, 16), 0u);          // no mana bar
}

TEST(potion_tier_pick_uses_highest_at_or_below)
{
    std::vector<PotionDef> p = { { 118, PotionKind::Healing, 1, 10 }, { 3928, PotionKind::Healing, 5, 18 },
                                 { 2456, PotionKind::Rejuvenation, 1, 8 }, { 18253, PotionKind::Rejuvenation, 4, 12 } };
    CHECK_EQ(PotionForTier(p, PotionKind::Healing, 5), 3928u);
    CHECK_EQ(PotionForTier(p, PotionKind::Healing, 3), 118u);
    CHECK_EQ(PotionForTier(p, PotionKind::Rejuvenation, 6), 18253u);
    CHECK_EQ(PotionForTier(p, PotionKind::Mana, 6), 0u);
}

TEST(potion_kind_pick_by_weight)
{
    CHECK(PickPotionKind(60, 30, 10, 0) == PotionKind::Healing);
    CHECK(PickPotionKind(60, 30, 10, 59) == PotionKind::Healing);
    CHECK(PickPotionKind(60, 30, 10, 60) == PotionKind::Mana);
    CHECK(PickPotionKind(60, 30, 10, 95) == PotionKind::Rejuvenation);
}

// Potions v2 (owner 2026-11-30): the Regeneration weight, and 15 ticks that add up to exactly the maximum.
TEST(potion_regeneration)
{
    CHECK(PickPotionKind(45, 25, 10, 20, 0) == PotionKind::Healing);
    CHECK(PickPotionKind(45, 25, 10, 20, 79) == PotionKind::Rejuvenation);
    CHECK(PickPotionKind(45, 25, 10, 20, 80) == PotionKind::Regeneration);
    CHECK(PickPotionKind(45, 25, 10, 0, 85) == PotionKind::Rejuvenation);   // no weight: never Regeneration
    uint32_t sum = 0;
    for (int t = 1; t <= 15; ++t)
        sum += RegenTick(1003, t, 15);
    CHECK_EQ(sum, 1003u);
    CHECK_EQ(RegenTick(1003, 0, 15), 0u);
    CHECK_EQ(RegenTick(1003, 16, 15), 0u);
}

// Workbench rules (m11-crafting): brackets, skill gates, the material curve (epic only from 60, steeper to 90), catalysts.
#include "Workbench.h"
TEST(workbench_rules)
{
    WorkbenchRules r;
    CHECK_EQ(WorkbenchBracket(1), 10);
    CHECK_EQ(WorkbenchBracket(25), 20);
    CHECK_EQ(WorkbenchBracket(90), 90);
    CHECK_EQ(WorkbenchSkill(10), 1);
    CHECK_EQ(WorkbenchSkill(90), 525);
    CHECK_EQ(WorkbenchMaterials(r, 2, 30), 6);
    CHECK_EQ(WorkbenchMaterials(r, 3, 30), 18);
    CHECK_EQ(WorkbenchMaterials(r, 4, 50), 0);      // no epics below 60
    CHECK_EQ(WorkbenchMaterials(r, 4, 60), 48);     // 6 x 8
    CHECK_EQ(WorkbenchMaterials(r, 4, 70), 6 * 10); // 8 + 7/3 = 10.33 -> 10
    CHECK_EQ(WorkbenchMaterials(r, 4, 90), 90);     // 6 x 15
    CHECK_EQ(WorkbenchCatalyst(2, 50), 0);
    CHECK_EQ(WorkbenchCatalyst(3, 20), 1);
    CHECK_EQ(WorkbenchCatalyst(3, 50), 2);
    CHECK_EQ(WorkbenchCatalyst(3, 80), 3);
    CHECK_EQ(WorkbenchCatalyst(4, 60), 3);
    CHECK_EQ(WorkbenchCopper(r, 2, 30), 15000u);    // 1g 50s
    CHECK_EQ(WorkbenchCopper(r, 4, 90), 450000u);   // 45g
}
