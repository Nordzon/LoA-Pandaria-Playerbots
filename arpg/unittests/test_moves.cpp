#include "TestHarness.h"
#include "Moves.h"

#include <cmath>

using namespace Arpg::Core;

TEST(moves_names_and_shapes)
{
    char const* const shapes[] = { "circle", "nova", "checkers", "meteors" };   // the table in Mechanics.cpp StartMoving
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
        CHECK(c > 60);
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

TEST(moves_undertow_can_be_escaped)
{
    // From 4 yd, 1 s to react (drifting in), the way out of the 10 yd circle against the pull, normal and half speed.
    for (int level : { 15, 90 })
    {
        float const cast = level == 90 ? 3.4f : 5.0f, run = 7.0f, pull = DriftSpeed(3.5f, run, 50);
        CHECK((10.0f - 2.0f) / (run - pull) + 1.0f < cast);
    }
}
