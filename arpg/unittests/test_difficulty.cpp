// Personal difficulty (change m35-difficulty): levels, XP factor, tiers, Champion modes, camp key per mode.
#include "TestHarness.h"
#include "Difficulty.h"
#include "Scaling.h"
#include "MonsterBands.h"
#include "ChampionCamps.h"

#include <cmath>

using namespace Arpg::Core;

TEST(difficulty_average_rounded)
{
    CHECK_EQ(AverageRounded({}), 0);
    CHECK_EQ(AverageRounded({ 30, 40 }), 35);
    CHECK_EQ(AverageRounded({ 30, 31 }), 31);      // 30.5 rounds up
    CHECK_EQ(AverageRounded({ 0, 0, 5 }), 2);      // 1.67
    CHECK_EQ(AverageRounded({ 5 }), 5);
}

TEST(difficulty_scaled_level)
{
    ScaleSettings s;
    s.levelBelowMin = -2;   // monsters +2 .. -1 around the player (live values)
    s.levelBelowMax = 1;
    s.maxLevel = 90;
    s.maxAbove = 5;
    // difficulty 0: as before (player + 2 .. player - 1)
    for (uint32_t seed = 0; seed < 4; ++seed)
    {
        int t = ScaledLevel(s, 1, 40, seed, 0);
        CHECK(t >= 39 && t <= 42);
    }
    // difficulty 5: +7 .. +4, capped at +5 -> 44 or 45
    for (uint32_t seed = 0; seed < 4; ++seed)
    {
        int t = ScaledLevel(s, 1, 40, seed, 5);
        CHECK(t >= 44 && t <= 45);
    }
    CHECK_EQ(int(ScaledLevel(s, 1, 40, 0, 5)), 45);   // seed 0 = below -2 -> 47 -> cap 45
    // server cap 90 and upward-only still hold
    CHECK_EQ(int(ScaledLevel(s, 1, 88, 0, 5)), 90);
    CHECK_EQ(int(ScaledLevel(s, 46, 40, 0, 5)), 0);
    // maxAbove 0 = no cap
    s.maxAbove = 0;
    CHECK_EQ(int(ScaledLevel(s, 1, 40, 0, 5)), 47);
}

TEST(difficulty_band_level)
{
    MonsterBand b;
    b.levelOffset = 3;   // Superunique
    CHECK_EQ(MonsterLevel(b, 40, 90), 43);
    CHECK_EQ(MonsterLevel(b, 40, 90, 1, 5), 44);
    CHECK_EQ(MonsterLevel(b, 40, 90, 5, 5), 45);   // owner: never past +5
    CHECK_EQ(MonsterLevel(b, 88, 90, 5, 5), 90);
    b.levelOffset = 2;   // Champion
    CHECK_EQ(MonsterLevel(b, 40, 90, 3, 5), 45);
    CHECK_EQ(MonsterLevel(b, 40, 90, 0, 5), 42);
}

TEST(difficulty_xp_mult)
{
    CHECK(std::fabs(DifficultyXpMult(1.25f, 3, 0, 5.0f) - 1.0f) < 1e-5f);   // difficulty 0 = core
    CHECK(std::fabs(DifficultyXpMult(1.25f, 0, 3, 5.0f) - 1.0f) < 1e-5f);   // monster not above
    // +3 at level 20: health 1.25, core 1.15, premium 1.15 -> 1.25
    CHECK(std::fabs(DifficultyXpMult(1.25f, 3, 3, 5.0f) - 1.25f) < 1e-4f);
    // +5: core bonus stops at +4 (1.2); health 1.44, premium 1.25 -> 1.5
    CHECK(std::fabs(DifficultyXpMult(1.44f, 5, 5, 5.0f) - 1.5f) < 1e-4f);
    // health ratio below 1 counts as 1
    CHECK(std::fabs(DifficultyXpMult(0.9f, 1, 1, 0.0f) - 1.0f / 1.05f) < 1e-4f);
}

TEST(difficulty_tiers)
{
    CHECK_EQ(TierCap(0, 5, 10), 0);
    CHECK_EQ(TierCap(7, 5, 10), 1);
    CHECK_EQ(TierCap(25, 5, 10), 5);
    CHECK_EQ(TierCap(300, 5, 10), 10);
    CHECK_EQ(TierCap(30, 0, 10), 0);
    CHECK(std::fabs(TierMult(0, 25.0f) - 1.0f) < 1e-6f);
    CHECK(std::fabs(TierMult(2, 25.0f) - 1.5f) < 1e-6f);
    CHECK(std::fabs(TierMult(10, 15.0f) - 2.5f) < 1e-6f);
}

TEST(difficulty_champion_modes)
{
    auto m = ParseChampionModes("100:-1:-1:1:1:0:1:1:1, 141:1:2:1.67:1.17:0:1.75:1:2, 200:0:0:3:1.33:1:3:2:2");
    CHECK_EQ(int(m.size()), 3);
    CHECK_EQ(m[0].minionsMin, -1);
    CHECK_EQ(m[1].minionsMin, 1);
    CHECK_EQ(m[1].minionsMax, 2);
    CHECK_EQ(m[1].itemsMax, 2);
    CHECK_EQ(m[2].minionsMax, 0);
    CHECK_EQ(m[2].affixBonus, 1);
    CHECK_EQ(m[2].itemsMin, 2);
    CHECK(std::fabs(m[2].healthMult - 3.0f) < 1e-6f);
    CHECK(std::fabs(ChampionMode(m, 9).campSize - 200.0f) < 1e-6f);   // clamped
    CHECK(std::fabs(ChampionMode(m, -1).campSize - 100.0f) < 1e-6f);
    // items at most 2 (owner), bad entries skipped, empty -> one normal mode
    auto c = ParseChampionModes("100:-1:-1:1:1:0:1:3:5, bad, 50:1:1:0:1:0:1:1:1");
    CHECK_EQ(int(c.size()), 1);
    CHECK_EQ(c[0].itemsMin, 2);
    CHECK_EQ(c[0].itemsMax, 2);
    CHECK_EQ(int(ParseChampionModes("").size()), 1);
    CHECK_EQ(ChampionModeFromName("duel"), 2);
    CHECK_EQ(ChampionModeFromName("x"), -1);
    CHECK(std::string(ChampionModeName(1)) == "fewer");
}

TEST(difficulty_camp_key_mode)
{
    CHECK(CampKey(0, 10.0f, 10.0f, 100.0f, 0) != CampKey(0, 10.0f, 10.0f, 100.0f, 2));
    CHECK_EQ(CampKey(0, 10.0f, 10.0f, 100.0f), CampKey(0, 10.0f, 10.0f, 100.0f, 0));
    CHECK(CampKey(1100, 10.0f, 10.0f, 200.0f, 2) != CampKey(1100, 10.0f, 10.0f, 200.0f, 1));
}
