// Superunique ground mechanics rules (change m13-superunique-mechanics).
#include "TestHarness.h"
#include "Mechanics.h"

#include <cmath>
#include <set>

using namespace Arpg::Core;

TEST(mechanics_hit_zone_is_5_pct_smaller_than_drawn)
{
    std::vector<GroundCircle> drawn = { { 0, 0, 10 } };
    auto hit = HitCircles(drawn, 95);
    CHECK(std::fabs(hit[0].r - 9.5f) < 1e-4f);
    CHECK(InsideCircles(drawn, 9.7f, 0));
    CHECK(!InsideCircles(hit, 9.7f, 0));     // on the drawn edge: not hit
    CHECK(InsideCircles(hit, 9.4f, 0));
}

TEST(mechanics_hit_is_90_pct_of_current_health_never_lethal)
{
    CHECK_EQ(MechanicHit(100000, 90, false, 50), 90000u);
    CHECK_EQ(MechanicHit(10000, 90, false, 50), 9000u);      // a second hit takes 90% of what is left
    CHECK_EQ(MechanicHit(100000, 90, true, 50), 45000u);     // the companion takes half
    CHECK_EQ(MechanicHit(100, 100, false, 50), 99u);         // never the whole bar
    CHECK_EQ(MechanicHit(1, 90, false, 50), 0u);
}

TEST(mechanics_stuns_capped_at_two_seconds)
{
    CHECK_EQ(CappedStunMs(4000, 2000), 2000u);
    CHECK_EQ(CappedStunMs(1500, 2000), 1500u);
}

TEST(mechanics_pick_two_is_stable_and_distinct)
{
    std::set<uint32_t> firsts;
    for (uint32_t id = 1; id < 200; ++id)
    {
        uint32_t a, b, a2, b2;
        PickTwo(id, 7, 11, a, b);
        PickTwo(id, 7, 11, a2, b2);
        CHECK(a == a2 && b == b2);
        CHECK(a != b);
        CHECK(a < 11 && b < 11);
        firsts.insert(a);
    }
    CHECK(firsts.size() >= 9u);   // spread over the shapes
    uint32_t a, b;
    PickTwo(5, 1, 1, a, b);
    CHECK(a == 0 && b == 0);
}

TEST(mechanics_anchor_and_cone_length)
{
    CHECK(AnchorOf(GroundShape::Cone) == ShapeAnchor::MobToPlayer);
    CHECK(AnchorOf(GroundShape::Nova) == ShapeAnchor::OnMob);
    CHECK(AnchorOf(GroundShape::Checkers) == ShapeAnchor::OnPlayer);
    CHECK(AnchorOf(GroundShape::Spiral) == ShapeAnchor::OnPlayer);   // owner 2026-12-06
    float L = ConeLengthFor(18.4f, 8, 40);
    CHECK(std::fabs(L * 0.92f - 18.4f) < 1e-3f);   // the largest circle sits on the player
    CHECK(ConeLengthFor(2, 8, 40) == 8);
    CHECK(ConeLengthFor(100, 8, 40) == 40);
}

TEST(mechanics_hit_zone_still_covers_the_middle_of_filled_shapes)
{
    // The 5% smaller hit circles must not open a safe hole in the middle of a filled shape.
    for (GroundShape sh : { GroundShape::Circle, GroundShape::Square, GroundShape::Triangle, GroundShape::Checkers })
    {
        auto hit = HitCircles(ShapeCircles(sh, 20), 95);
        CHECK(InsideCircles(hit, 0, 0));
    }
}

TEST(mechanics_cast_time_shortens_with_level)
{
    CHECK_EQ(MechanicCastMs(5000, 1, 10, 200, 10, 1000), 5000u);
    CHECK_EQ(MechanicCastMs(5000, 10, 10, 200, 10, 1000), 5000u);
    CHECK_EQ(MechanicCastMs(5000, 19, 10, 200, 10, 1000), 5000u);
    CHECK_EQ(MechanicCastMs(5000, 20, 10, 200, 10, 1000), 4800u);
    CHECK_EQ(MechanicCastMs(5000, 55, 10, 200, 10, 1000), 4200u);
    CHECK_EQ(MechanicCastMs(5000, 90, 10, 200, 10, 1000), 3400u);   // owner: level 90 casts in 3.4 s
    CHECK_EQ(MechanicCastMs(2000, 90, 10, 200, 10, 1500), 1500u);   // floor
}

// --- m18-low-level-balance (owner 2026-12-04) ---
TEST(mechanic_pick_four_distinct)                          // 2 big + 2 small shapes, all different, stable per id
{
    for (uint32_t id = 1; id < 400; ++id)
    {
        uint32_t o[4];
        PickFour(id, 13, 11, o);
        for (int i = 0; i < 4; ++i)
        {
            CHECK(o[i] < 11u);
            for (int j = i + 1; j < 4; ++j)
                CHECK(o[i] != o[j]);
        }
        uint32_t a = 0, b = 0;
        PickTwo(id, 13, 11, a, b);
        CHECK_EQ(o[0], a);                                 // the big pair stays what it was before m18
        CHECK_EQ(o[1], b);
        uint32_t again[4];
        PickFour(id, 13, 11, again);
        CHECK_EQ(again[2], o[2]);
        CHECK_EQ(again[3], o[3]);
    }
    uint32_t o[4];
    PickFour(5, 13, 3, o);                                 // only 3 shapes: the small ones use the third
    CHECK(o[2] != o[0] && o[2] != o[1]);
}

TEST(mechanic_small_hit_max_health)
{
    CHECK_EQ(MechanicHitMax(10000, 50, false, 50), 5000u); // 50% of max health
    CHECK_EQ(MechanicHitMax(10000, 50, true, 50), 2500u);  // the companion half of that
}

TEST(mechanic_cycle_steps)                                 // small A, big A, small B, big B, repeat
{
    bool isSmall = false; int which = -1;
    MechanicStep(0, true, isSmall, which); CHECK(isSmall); CHECK_EQ(which, 0);
    MechanicStep(1, true, isSmall, which); CHECK(!isSmall); CHECK_EQ(which, 0);
    MechanicStep(2, true, isSmall, which); CHECK(isSmall); CHECK_EQ(which, 1);
    MechanicStep(3, true, isSmall, which); CHECK(!isSmall); CHECK_EQ(which, 1);
    MechanicStep(4, true, isSmall, which); CHECK(isSmall); CHECK_EQ(which, 0);
    MechanicStep(1, false, isSmall, which); CHECK(!isSmall); CHECK_EQ(which, 1);
}

TEST(superunique_cc_steps)                                 // 70% -> 90% -> 99% shorter
{
    std::vector<int> const tiers = ParsePctList("70, 90,99");
    CHECK_EQ(tiers.size(), size_t(3));
    CHECK_EQ(CcReductionPct(0, tiers), 70);
    CHECK_EQ(CcReductionPct(1, tiers), 90);
    CHECK_EQ(CcReductionPct(2, tiers), 99);
    CHECK_EQ(CcReductionPct(7, tiers), 99);
    CHECK_EQ(CcReducedMs(4000, 70, 50), 1200);
    CHECK_EQ(CcReducedMs(4000, 90, 50), 400);
    CHECK_EQ(CcReducedMs(4000, 99, 50), 50);              // 40 ms -> the floor
    CHECK_EQ(CcReducedMs(-1, 99, 50), -1);                 // permanent: untouched
    CHECK_EQ(CcReductionPct(0, ParsePctList("")), 0);
}

TEST(mechanics_hit_reduced_by_damage_taken_effects)
{
    // Owner's example: 1000 health, 90% = 900, -20% damage taken and -20% physical damage taken -> 576.
    CHECK_EQ(ReducedHit(MechanicHit(1000, 90, false, 50), 0.8f * 0.8f, 999), 576u);
    CHECK_EQ(ReducedHit(900, 1.0f, 999), 900u);                 // no cooldowns
    CHECK_EQ(ReducedHit(900, 1.2f, 999), 999u);                 // more damage taken, still never lethal
    CHECK_EQ(ReducedHit(500, 0.6f, 0xFFFFFFFFu), 300u);         // small skill: no cap
    CHECK_EQ(ReducedHit(500, -1.0f, 0xFFFFFFFFu), 0u);          // clamped
}

TEST(mechanics_player_cc_window)
{
    // Frostbolt (15 s slow) every 12 s from one Superunique: full, then halved while the 30 s window is open.
    PlayerCcWindow w;
    CHECK_EQ(PlayerCcPct(w, 1000, 30000, 50), 0);       // first: full, opens the window
    CHECK_EQ(PlayerCcPct(w, 13000, 30000, 50), 50);
    CHECK_EQ(PlayerCcPct(w, 25000, 30000, 50), 50);
    CHECK_EQ(PlayerCcPct(w, 30999, 30000, 50), 50);     // still inside (29.999 s after the first)
    CHECK_EQ(PlayerCcPct(w, 31000, 30000, 50), 0);      // window over: full again, new window
    CHECK_EQ(PlayerCcPct(w, 40000, 30000, 50), 50);
    CHECK_EQ(CcReducedMs(15000, PlayerCcPct(w, 41000, 30000, 50), 50), 7500);

    PlayerCcWindow wrap;                                  // getMSTime() wraps around
    CHECK_EQ(PlayerCcPct(wrap, 0xFFFFF000u, 30000, 50), 0);
    CHECK_EQ(PlayerCcPct(wrap, 0x00001000u, 30000, 50), 50);
    PlayerCcWindow off;
    CHECK_EQ(PlayerCcPct(off, 5, 0, 50), 0);              // window 0 = rule off
    CHECK_EQ(PlayerCcPct(off, 6, 0, 50), 0);
}
