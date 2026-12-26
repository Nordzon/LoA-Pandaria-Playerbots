#include "TestHarness.h"
#include "Mechanics.h"
#include "Moves.h"

#include <cmath>

using namespace Arpg::Core;

TEST(moves_names_and_shapes)
{
    char const* const shapes[] = { "circle", "nova", "checkers", "meteors", "lane", "wall", "cones", "halfmoon" };   // the table in Mechanics.cpp StartMoving
    for (int i = 0; i < MoveSkillCount; ++i)
    {
        CHECK(MoveFromName(MoveName(MoveSkill(i))) == MoveSkill(i));
        GroundShape g;
        CHECK(GroundShapeFromName(shapes[i], g));
        CHECK(g == MoveShape(MoveSkill(i)));
    }
    CHECK(MoveFromName("circle") == MoveSkill::None);
    CHECK(MoveFromName("none") == MoveSkill::None);
}

TEST(moves_every_superunique_has_one_and_all_are_used)
{
    int n[MoveSkillCount] = {};
    for (uint32_t id = 1000; id < 1400; ++id)
    {
        CHECK(MoveFor(id) == MoveFor(id));
        ++n[int(MoveFor(id))];
    }
    for (int c : n)
        CHECK(c > 25);
}

TEST(moves_every_third_skill)
{
    CHECK(!MoveDue(0, 3));
    CHECK(!MoveDue(1, 3));
    CHECK(MoveDue(2, 3));
    CHECK(!MoveDue(3, 3));
    CHECK(MoveDue(5, 3));
    CHECK(MoveDue(0, 1));
    CHECK(!MoveDue(7, 0));
}

TEST(moves_time_to_react_and_drift_limit)
{
    CHECK_EQ(MoveAtMs(5000, 2500), 2500u);
    CHECK_EQ(MoveAtMs(3400, 2500), 900u);    // level 90: earlier, so 2.5 s stay
    CHECK_EQ(MoveAtMs(8000, 2500), 4000u);
    CHECK_EQ(MoveAtMs(2000, 2500), 300u);
    CHECK(std::fabs(DriftSpeed(3.5f, 7.0f, 50) - 3.5f) < 0.001f);
    CHECK(std::fabs(DriftSpeed(3.5f, 3.5f, 50) - 1.75f) < 0.001f);   // slowed
    CHECK(DriftSpeed(3.5f, 0.0f, 50) == 0.0f);
    CHECK(DriftSpeed(6.0f, 7.0f, 100) < 7.0f);   // never as fast as the player
}

// m56: Headwind at level 90 (3.4 s), 1 s to react while drifting out: from the middle of the wall back inside, against the wind.
TEST(moves_headwind_wall_and_trade_size)
{
    float const run = 7.0f, wind = DriftSpeed(3.5f, run, 50), inner = 36 * 0.366f;
    CHECK(InsideShape(GroundShape::Wall, 36, 18, 0, 0.5f));
    CHECK(!InsideShape(GroundShape::Wall, 36, 0, 0, 0.0f));
    CHECK(!InsideShape(GroundShape::Wall, 36, 12.5f, 0, 0.0f));
    CHECK(!InsideShape(GroundShape::Wall, 36, 24, 0, 0.0f));
    CHECK(3.0f + wind * 3.4f > inner);                                            // standing still in melee: blown into it
    CHECK((18.0f + wind * 1.0f - 22.8f + 0.5f) <= 0.5f + run);                    // or out past it, with the wind
    CHECK((15.0f + wind * 0.5f - inner) / (run - wind) + 0.5f < 3.4f);
    int hit = 0;                                                                  // all around, no way through halfway out
    for (int i = 0; i < 360; ++i)
        hit += InsideShape(GroundShape::Wall, 36, std::cos(0.0174533f * float(i)) * 18, std::sin(0.0174533f * float(i)) * 18, 0.0f);
    CHECK(hit > 350);
    CHECK_EQ(OutlinePieces(GroundShape::Wall, 36).size(), size_t(12));
    CHECK_EQ(FillPieces(GroundShape::Wall, 36).size(), size_t(12));
    // Trade Places: the half-moon reaches past the player, who can still leave it.
    for (float d : { 3.0f, 12.0f, 30.0f })
    {
        float const s = TradeSize(24, d);
        CHECK(InsideShape(GroundShape::HalfMoon, s, d, 0, 0.5f));
        CHECK(s * 0.56f - d < 12.0f);
    }
}

// Standing inside the monster (up to 0.3 yd from its middle, any side) is hit by the shapes that start at it.
TEST(moves_inside_the_monster_is_not_safe)
{
    for (GroundShape g : { GroundShape::Lane, GroundShape::HalfMoon, GroundShape::Cone })
        for (float x : { -0.3f, 0.0f, 0.3f })
            CHECK(InsideShape(g, 20 + SetBack(g), SetBack(g) + x, 0, ShapeHitMargin(20, 95)));
    CHECK(SetBack(GroundShape::Cones) == 0.0f);
}

TEST(moves_undertow_can_be_escaped)
{
    // From 4 yd, 1 s to react (drifting in), the way out of the 10 yd circle against the pull, normal and half speed.
    for (int level : { 15, 90 })
    {
        float const cast = level == 90 ? 3.4f : 5.0f, run = 7.0f, pull = DriftSpeed(3.5f, run, 50);
        CHECK((10.0f - 2.0f) / (run - pull) + 1.0f < cast);
    }
}
