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
