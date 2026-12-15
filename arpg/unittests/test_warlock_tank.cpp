// Warlock tank maths (change m20b-warlock-tank).
#include "TestHarness.h"
#include "WarlockTank.h"

#include <cmath>

using namespace Arpg::Core;

TEST(warlock_vengeance_first_hit_is_half_of_plate)
{
    // 10000 melee hit, 2 s swing: equilibrium 10000 x 1.5% x 0.5/s x 20 s = 1500, 66% = 990, at 50% = 495 (above 1.5% = 75).
    CHECK(std::fabs(VengeanceSpAfterHit(0.0f, 0, 20000, 10000, false, 2000.0f, 1.0f, 50, 500000) - 495.0f) < 1e-2f);
    // A spell hit: 1.5% x 2.5 = 375 x 50% = 187.5 (its equilibrium, 1/60 per second, is lower).
    CHECK(std::fabs(VengeanceSpAfterHit(0.0f, 0, 20000, 10000, true, 0.0f, 1.0f, 50, 500000) - 187.5f) < 1e-2f);
    // Small hits still give some (fractions are kept by the caller).
    CHECK(VengeanceSpAfterHit(0.0f, 0, 20000, 35, false, 2000.0f, 1.0f, 50, 500000) > 1.0f);
}

TEST(warlock_vengeance_decays_with_the_buff_and_caps)
{
    // Half the buff time left: 2000 old -> 1000, plus 75 (above the 495 floor).
    CHECK(std::fabs(VengeanceSpAfterHit(2000.0f, 10000, 20000, 10000, false, 2000.0f, 1.0f, 50, 500000) - 1075.0f) < 1e-2f);
    // Never above pct% of maximum health.
    CHECK(std::fabs(VengeanceSpAfterHit(1e9f, 20000, 20000, 10000, false, 2000.0f, 1.0f, 50, 1000) - 500.0f) < 1e-2f);
    CHECK(VengeanceSpAfterHit(100.0f, 20000, 20000, 10000, false, 2000.0f, 1.0f, 0, 500000) == 0.0f);
}

TEST(warlock_fury_per_pct_of_health_lost)
{
    CHECK(FuryFromHit(10000, 100000, 3.0f) == 30);     // 10% -> 30
    CHECK(FuryFromHit(500, 100000, 3.0f) == 1);        // 0.5% -> 1.5 -> 1
    CHECK(FuryFromHit(10000, 0, 3.0f) == 0);
}

TEST(warlock_slash_heal_pct)
{
    CHECK(SlashHeal(1000, 15) == 150);
    CHECK(SlashHeal(1000, 0) == 0);
}

TEST(warlock_siphon_split_upfront_and_ticks)
{
    uint32_t up = 0, tick = 0;
    SplitSiphon(1000, 20, 6, up, tick);     // 200 now, 800 over 6 ticks = 133 each
    CHECK(up == 200);
    CHECK(tick == 133);
    SplitSiphon(3, 20, 6, up, tick);        // tiny hits still tick
    CHECK(up == 0);
    CHECK(tick == 1);
}

TEST(warlock_siphon_stacks_cap_and_replace_oldest)
{
    std::vector<SiphonStack> v;
    for (uint64_t i = 1; i <= 5; ++i)
    {
        SiphonStack s; s.perTick = uint32_t(i * 10); s.order = i; s.ticksLeft = 6;
        AddSiphonStack(v, s, 5);
    }
    CHECK(v.size() == 5u);
    SiphonStack fresh; fresh.perTick = 999; fresh.order = 6; fresh.ticksLeft = 6;
    AddSiphonStack(v, fresh, 5);             // the 6th replaces the oldest (order 1, 10 per tick)
    CHECK(v.size() == 5u);
    bool hasOld = false, hasNew = false;
    for (auto const& s : v)
    {
        hasOld = hasOld || s.perTick == 10;
        hasNew = hasNew || s.perTick == 999;
    }
    CHECK(!hasOld);
    CHECK(hasNew);
}

TEST(warlock_siphon_single_target_mult)
{
    CHECK(SiphonTargetMult(1, 2.0f) == 2.0f);    // one enemy: doubled
    CHECK(SiphonTargetMult(2, 2.0f) == 1.0f);    // a pack: stock
    CHECK(SiphonTargetMult(0, 2.0f) == 1.0f);
    CHECK(SiphonTargetMult(1, 0.5f) == 1.0f);    // never lowers damage
}
