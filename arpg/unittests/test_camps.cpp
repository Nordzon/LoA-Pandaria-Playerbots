// Champion camps (change m9-champion-camps): squares and the "wants a Champion" rule.
#include "TestHarness.h"
#include "ChampionCamps.h"
#include "Scaling.h"
#include "AffixEffects.h"
#include "LootSubstitution.h"
#include "Gathering.h"

using namespace Arpg::Core;

TEST(camp_key_squares)
{
    CHECK_EQ(CampKey(0, 10.0f, 10.0f, 100.0f), CampKey(0, 99.0f, 1.0f, 100.0f));       // same square
    CHECK(CampKey(0, 10.0f, 10.0f, 100.0f) != CampKey(0, 101.0f, 10.0f, 100.0f));     // next square east
    CHECK(CampKey(0, -1.0f, 10.0f, 100.0f) != CampKey(0, 1.0f, 10.0f, 100.0f));       // across 0
    CHECK(CampKey(0, 10.0f, 10.0f, 100.0f) != CampKey(1, 10.0f, 10.0f, 100.0f));      // other map
    CHECK_EQ(CampKey(870, -5000.0f, 3000.0f, 0.0f), CampKey(870, -5000.0f, 3000.0f, 1.0f));   // size 0 -> 1
}

TEST(camp_wants_champion)
{
    CHECK(CampWantsChampion(false, 100, 0, 4, 4));
    CHECK(!CampWantsChampion(true, 100, 0, 9, 4));      // already has one
    CHECK(!CampWantsChampion(false, 100, 200, 9, 4));   // respawn delay running
    CHECK(CampWantsChampion(false, 200, 200, 9, 4));    // delay over
    CHECK(!CampWantsChampion(false, 100, 0, 3, 4));     // too few monsters
    CHECK(CampWantsChampion(false, 100, 0, 1, 0));      // min 0 counts as 1
}

TEST(superunique_square_abandoned)
{
    CHECK(!SquareAbandoned(100, 150, 120));              // near 50 s ago: kept
    CHECK(SquareAbandoned(100, 221, 120));               // nobody near for 121 s: despawned
    CHECK(!SquareAbandoned(300, 200, 120));              // seen "in the future" (clock order): kept
    CHECK(CampKey(1, 800.0f, -2000.0f, 400.0f) == CampKey(1, 1199.0f, -1601.0f, 400.0f));   // one 400-yd square
    CHECK(CampKey(1, 800.0f, -2000.0f, 400.0f) != CampKey(1, 1201.0f, -2000.0f, 400.0f));
}

TEST(trash_level_below)
{
    ScaleSettings s;
    s.levelBelowMin = 2;
    s.levelBelowMax = 4;
    CHECK_EQ(LevelBelow(s, 0), 2);
    CHECK_EQ(LevelBelow(s, 1), 3);
    CHECK_EQ(LevelBelow(s, 2), 4);
    CHECK_EQ(LevelBelow(s, 3), 2);                      // seed wraps
    CHECK_EQ(int(ScaledLevel(s, 1, 60, 1)), 57);       // 60 - 3
    CHECK_EQ(int(ScaledLevel(s, 58, 60, 0)), 0);       // already at/above 58: upward-only, unchanged
    ScaleSettings around;                               // 2026-11-29: from 1 above to 4 below
    around.levelBelowMin = -1;
    around.levelBelowMax = 4;
    CHECK_EQ(LevelBelow(around, 0), -1);
    CHECK_EQ(LevelBelow(around, 5), 4);
    CHECK_EQ(int(ScaledLevel(around, 1, 60, 0)), 61);  // one above
    CHECK_EQ(int(ScaledLevel(around, 1, 60, 5)), 56);
    ScaleSettings none;
    CHECK_EQ(int(ScaledLevel(none, 1, 60, 7)), 60);    // range 0..0 = the player level
    s.levelBelowMin = 5; s.levelBelowMax = 1;           // max below min = min
    CHECK_EQ(LevelBelow(s, 9), 5);
}

TEST(caster_power_formulas)
{
    CHECK_EQ(HealProcDamagePct(500, false), 2000);     // T1 single: 5 % chance -> 20 % of the heal
    CHECK_EQ(HealProcDamagePct(3500, false), 6000);    // T5: 35 % -> 60 %
    CHECK_EQ(HealProcDamagePct(2000, false), 4000);    // halfway
    CHECK_EQ(HealProcDamagePct(100, false), 2000);     // clamped low
    CHECK_EQ(HealProcDamagePct(1000, true), 1000);     // nova T1: 10 % -> 10 %
    CHECK_EQ(HealProcDamagePct(4500, true), 3000);     // nova T5: 45 % -> 30 %
    CHECK_EQ(SteadyPackReduction(7000, 1), 0);         // one attacker: nothing
    CHECK_EQ(SteadyPackReduction(7000, 3), 1400);      // 2 extra x 7 %
    CHECK_EQ(SteadyPackReduction(7000, 9), 2800);      // at most 4 extra
    CHECK_EQ(SteadyPackReduction(1000, 5), 400);       // T1 10 %: 1 % per extra attacker
}

TEST(spec_weighted_drops)
{
    CHECK_EQ(SpecBucket(0, 65, 25), 0);
    CHECK_EQ(SpecBucket(64, 65, 25), 0);
    CHECK_EQ(SpecBucket(65, 65, 25), 1);
    CHECK_EQ(SpecBucket(89, 65, 25), 1);
    CHECK_EQ(SpecBucket(90, 65, 25), 2);
    CHECK_EQ(SpecBucket(50, 0, 0), 2);                  // off
    CHECK_EQ(int(ClassArmorSubclass(1, 39)), 3);        // Warrior: mail before 40
    CHECK_EQ(int(ClassArmorSubclass(1, 40)), 4);        // plate from 40
    CHECK_EQ(int(ClassArmorSubclass(10, 90)), 2);       // Monk: leather
    CHECK_EQ(int(ClassArmorSubclass(8, 90)), 1);        // Mage: cloth
    CHECK_EQ(int(ClassMainStats(10).size()), 2);        // Monk: Agility + Intellect
    CHECK_EQ(int(ClassMainStats(8).size()), 1);         // Mage: Intellect
}

TEST(gathering_catch_up)
{
    CHECK_EQ(SkinningRequired(5), 0);
    CHECK_EQ(SkinningRequired(15), 50);
    CHECK_EQ(SkinningRequired(60), 300);
    std::vector<GatherNode> nodes = { { 1, 900 }, { 65, 400 }, { 125, 300 }, { 230, 200 }, { 1, 50 } };
    CHECK_EQ(PickFallbackNode(nodes, 1), 0);       // Copper (the common one of the two level-1 nodes)
    CHECK_EQ(PickFallbackNode(nodes, 100), 1);     // Tin at 100
    CHECK_EQ(PickFallbackNode(nodes, 300), 3);     // Thorium itself when you can mine it
    std::vector<GatherNode> shared = { { 1, 5075, 209311 }, { 1, 2609, 1731 } };   // Ghost Iron shares Copper's lock
    CHECK_EQ(PickFallbackNode(shared, 1), 1);      // the older node (Copper), not the more common one
    std::vector<GatherNode> none = { { 50, 1 } };
    CHECK_EQ(PickFallbackNode(none, 10), -1);
    CHECK_EQ(LeatherBracket(1), 0);                // Light Leather
    CHECK_EQ(LeatherBracket(160), 2);              // Heavy
    CHECK_EQ(LeatherBracket(600), 8);              // Exotic
}

TEST(skinnable_level)
{
    CHECK_EQ(SkinnableLevel(1), 10);      // skill 1: up to level 10 (no requirement below 10)
    CHECK_EQ(SkinnableLevel(110), 22);    // the owner's plainstrider (level 22 needs 110: from 20 on, level x 5)
    CHECK_EQ(SkinnableLevel(300), 60);
}

TEST(level_nodes)
{
    std::vector<int> const tiers = { 60, 1, 68, 20, 65 };
    CHECK_EQ(TierFor(tiers, 64), 60);
    CHECK_EQ(TierFor(tiers, 65), 65);
    CHECK_EQ(TierFor(tiers, 90), 68);
    CHECK_EQ(TierFor(tiers, 0), 0);
    CHECK_EQ(WeightedPick({ 0, 3, 1 }, 2), 1);
    CHECK_EQ(WeightedPick({ 0, 3, 1 }, 3), 2);
    CHECK_EQ(WeightedPick({ 0, 0 }, 7), -1);
    CHECK_EQ(SpawnRoll(5, 1), SpawnRoll(5, 1));   // a spot keeps its choice
    int kept = 0;
    for (uint32_t id = 200000; id < 210000; ++id)
        kept += SpawnRoll(id, 1) % 100 < 20 ? 1 : 0;
    CHECK(kept > 1850 && kept < 2150);            // neighbouring ids spread evenly
}
