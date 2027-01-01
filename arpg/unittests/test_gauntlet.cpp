// The Gauntlet (change m83-gauntlet): opponents by level, XP cap and minimum, nodes per chamber.
#include "TestHarness.h"
#include "Gauntlet.h"

#include <random>
#include <set>

using namespace Arpg::Core;

TEST(gauntlet_opponents_fit_the_level)
{
    std::vector<GauntletCandidate> all;
    for (uint32_t i = 0; i < 12; ++i) all.push_back({ 100 + i, 1000 + i, 70, 74 });
    for (uint32_t i = 0; i < 12; ++i) all.push_back({ 200 + i, 2000 + i, 10, 20 });
    std::mt19937 rng(5);
    auto rand = [&](uint32_t n) { return uint32_t(rng() % n); };
    std::set<std::vector<uint32_t>> orders;
    for (int i = 0; i < 200; ++i)
    {
        std::vector<uint32_t> const got = GauntletOpponents(all, 72, 2, 10, rand);
        CHECK_EQ(got.size(), size_t(10));
        CHECK_EQ(std::set<uint32_t>(got.begin(), got.end()).size(), size_t(10));
        for (uint32_t id : got)
            CHECK(id >= 100 && id < 112);
        orders.insert(got);
    }
    CHECK(orders.size() > 100);   // a different line-up every run
}

TEST(gauntlet_opponents_fill_up_from_the_closest_zones)
{
    std::vector<GauntletCandidate> const all = { { 1, 11, 70, 72 }, { 2, 12, 60, 65 }, { 3, 13, 10, 20 }, { 4, 11, 71, 73 } };
    auto rand = [](uint32_t) { return 0u; };
    std::vector<uint32_t> const two = GauntletOpponents(all, 72, 2, 2, rand);
    CHECK_EQ(two.size(), size_t(2));
    CHECK(two[0] == 1 || two[0] == 4);       // the same monster in two pools counts once
    CHECK_EQ(two[1], 2u);
    CHECK_EQ(GauntletOpponents(all, 72, 2, 10, rand).size(), size_t(3));
    CHECK_EQ(GauntletOpponents({}, 72, 2, 10, rand).size(), size_t(0));
}

TEST(gauntlet_level_gap)
{
    CHECK_EQ(GauntletLevelGap({ 1, 1, 70, 72 }, 71), 0);
    CHECK_EQ(GauntletLevelGap({ 1, 1, 70, 72 }, 75), 3);
    CHECK_EQ(GauntletLevelGap({ 1, 1, 70, 72 }, 66), 4);
    CHECK_EQ(GauntletLevelGap({ 1, 1, 70, 0 }, 79), 0);
    CHECK_EQ(GauntletLevelGap({ 1, 1, 70, 0 }, 81), 2);
}

TEST(gauntlet_xp)
{
    CHECK_EQ(GauntletKillXp(3070, 16640, 50.0f, 10), 832u);      // level 20: capped at 5 % of the level a kill
    CHECK_EQ(GauntletKillXp(20800, 830000, 50.0f, 10), 20800u);  // level 72: below the cap
    CHECK_EQ(GauntletKillXp(3070, 16640, 0.0f, 10), 3070u);
    CHECK_EQ(GauntletFinishXp(6.0, 8670000, 10.0f), 346800u);    // level 85: 6 % from the kills, lifted to 10 %
    CHECK_EQ(GauntletFinishXp(25.0, 830000, 10.0f), 0u);
    CHECK_EQ(GauntletFinishXp(0.0, 0, 10.0f), 0u);
}

TEST(gauntlet_nodes)
{
    int sum = 0;
    for (int i = 0; i < 10; ++i)
        sum += GauntletNodes(15, 10, i);
    CHECK_EQ(sum, 15);
    CHECK_EQ(GauntletNodes(15, 10, 0), 2);
    CHECK_EQ(GauntletNodes(15, 10, 9), 1);
    CHECK_EQ(GauntletNodes(15, 10, 10), 0);
    CHECK_EQ(GauntletNodes(0, 10, 0), 0);
}
