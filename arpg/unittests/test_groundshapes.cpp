// Ground mechanics built from circles (change m13-superunique-mechanics): what you see is what hits.
#include "TestHarness.h"
#include "GroundShapes.h"

#include <cmath>

using namespace Arpg::Core;

TEST(groundshapes_square_covers_middle_and_corners_not_outside)
{
    auto c = ShapeCircles(GroundShape::Square, 20);
    CHECK_EQ(c.size(), size_t(4));
    CHECK(InsideCircles(c, 0, 0));
    CHECK(InsideCircles(c, 8, 8));
    CHECK(!InsideCircles(c, 16, 0));
}

TEST(groundshapes_cone_is_a_line_of_growing_overlapping_circles)
{
    auto c = ShapeCircles(GroundShape::Cone, 20);
    CHECK_EQ(c.size(), size_t(4));
    for (size_t i = 1; i < c.size(); ++i)
    {
        CHECK(c[i].r > c[i - 1].r);
        CHECK(c[i].x - c[i - 1].x < c[i].r + c[i - 1].r);   // overlapping: no gap along the line
    }
    CHECK(InsideCircles(c, 18, 0));
    CHECK(!InsideCircles(c, -3, 0));    // behind the caster is safe
    CHECK(!InsideCircles(c, 5, 8));     // beside the narrow end is safe
}

TEST(groundshapes_triangle_overlaps_in_the_middle)
{
    auto c = ShapeCircles(GroundShape::Triangle, 20);
    CHECK_EQ(c.size(), size_t(3));
    CHECK(InsideCircles(c, 0, 0));
    CHECK(!InsideCircles(c, -12, 0));
}

TEST(groundshapes_nova_safe_centre_and_gap_rings_closed)
{
    auto c = ShapeCircles(GroundShape::Nova, 20);
    CHECK(c.size() > 20u);
    CHECK(InsideCircles(c, 0, 0));        // centre circle (radius 4.4) catches melee
    CHECK(!InsideCircles(c, 5.5f, 0));    // safe band between the centre and the inner ring
    CHECK(!InsideCircles(c, 13.5f, 0));   // between the rings (9 and 18) safe
    CHECK(InsideCircles(c, 9, 0));
    // owner 2026-12-06: two more rings (27, 36) with safe gaps - ranged is not safe standing back
    CHECK(InsideCircles(c, 27, 0));
    CHECK(InsideCircles(c, 0, 36));
    CHECK(!InsideCircles(c, 22.5f, 0));
    CHECK(!InsideCircles(c, 31.5f, 0));
    // no gap to slip through the inner ring: sample its whole circumference
    bool closed = true;
    for (int i = 0; i < 360; ++i)
    {
        float a = float(i) * 3.14159265f / 180.0f;
        closed = closed && InsideCircles(c, 9 * std::cos(a), 9 * std::sin(a));
    }
    CHECK(closed);
}

TEST(groundshapes_checkers_dark_cells_hit_light_cells_safe)
{
    auto c = ShapeCircles(GroundShape::Checkers, 25);   // 5 yd cells
    CHECK_EQ(c.size(), size_t(13));
    CHECK(InsideCircles(c, 0, 0));      // centre cell dark
    CHECK(!InsideCircles(c, 5, 0));     // next cell light
    CHECK(InsideCircles(c, 5, 5));      // diagonal dark
}

TEST(groundshapes_cross_hits_diagonals_not_the_sides)
{
    auto c = ShapeCircles(GroundShape::Cross, 30);
    CHECK(InsideCircles(c, 0, 0));
    CHECK(InsideCircles(c, 7, 7));
    CHECK(InsideCircles(c, 7, -7));
    CHECK(!InsideCircles(c, 10, 0));    // between the arms is safe
    CHECK(!InsideCircles(c, 0, -10));
    // owner 2026-12-06: X's on the corners too, reaching about twice as far (~31 yd at size 30)
    CHECK(InsideCircles(c, 15, 15));    // corner X centre
    CHECK(InsideCircles(c, 15 + 7, 15 - 7));   // its other arm
    CHECK(InsideCircles(c, 21, 21));    // the long diagonal out to the corner X's tip
    CHECK(!InsideCircles(c, 15, 0));    // between the corner X's
    CHECK(!InsideCircles(c, 0, 15));
}

TEST(groundshapes_fill_covers_the_circle_with_fixed_bursts)
{
    CHECK_EQ(FillCircle(3, 4).size(), size_t(1));   // smaller than one burst: one in the middle
    auto f = FillCircle(10, 4);
    CHECK(f.size() > 1u);
    bool covered = true;
    for (int i = 0; i < 72; ++i)
        for (float d : { 0.0f, 3.0f, 6.0f, 9.0f })
        {
            float a = float(i) * 3.14159265f / 36.0f;
            covered = covered && InsideCircles(f, d * std::cos(a), d * std::sin(a));
        }
    CHECK(covered);
    CHECK(FillCircle(5, 0).empty());
}

TEST(groundshapes_new_four_spiral_lane_halfmoon_meteors)
{
    auto sp = ShapeCircles(GroundShape::Spiral, 30);
    CHECK(sp.size() > 12u);
    CHECK(!InsideCircles(sp, 0, 0));            // the mob's spot is clear of arms
    auto ln = ShapeCircles(GroundShape::Lane, 30);
    CHECK(InsideCircles(ln, 15, 0));
    CHECK(InsideCircles(ln, 28, 1));
    CHECK(!InsideCircles(ln, 15, 5));           // a sidestep clears it
    CHECK(!InsideCircles(ln, -4, 0));           // behind the mob
    auto hm = ShapeCircles(GroundShape::HalfMoon, 30);
    CHECK(InsideCircles(hm, 6, 0));
    CHECK(InsideCircles(hm, 6, 8));
    CHECK(!InsideCircles(hm, -8, 0));           // behind the mob is safe
    CHECK(!InsideCircles(hm, 20, 0));           // beyond its reach
    auto mt = ShapeCircles(GroundShape::Meteors, 32);
    CHECK_EQ(mt.size(), size_t(7));
    CHECK(InsideCircles(mt, 0, 0));             // one lands on the player
}
