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

// --- m43-ground-shapes: exact shapes drawn by our client art ---
#include "ground_shape_samples.inc"   // written by arpg/client-patch/ground_shapes.py --samples

TEST(groundshapes_exact_matches_client_art)
{
    int const n = GroundSampleGrid;
    for (auto const& smp : GroundSamples)
    {
        GroundShape sh;
        CHECK(GroundShapeFromName(smp.name, sh));
        int wrong = 0, inside = 0;
        for (int i = 0; i < n; ++i)       // row = x (forward), column = y (left), -2..2 sizes
            for (int j = 0; j < n; ++j)
            {
                float const x = (float(i) / float(n - 1) * 4.0f - 2.0f) * 20.0f, y = (float(j) / float(n - 1) * 4.0f - 2.0f) * 20.0f;
                float const d = ShapeDistance(sh, 20.0f, x, y);
                bool const want = smp.rows[i][j] == '#';
                inside += want;
                if (std::fabs(d) > 0.01f && (d < 0.0f) != want)   // points on the very edge may round either way
                    ++wrong;
            }
        CHECK_EQ(wrong, 0);
        CHECK(inside > 0);
    }
}

TEST(groundshapes_exact_safe_zones)
{
    using G = GroundShape;
    CHECK(InsideShape(G::Cone, 20, 18, 0, 0));
    CHECK(!InsideShape(G::Cone, 20, -1, 0, 0));      // behind the caster
    CHECK(!InsideShape(G::Cone, 20, 10, 5, 0));      // beside the slice
    CHECK(InsideShape(G::Lane, 30, 15, 2, 0));
    CHECK(!InsideShape(G::Lane, 30, 15, 4, 0));      // a sidestep clears it
    CHECK(!InsideShape(G::HalfMoon, 24, -1, 0, 0));
    CHECK(InsideShape(G::Nova, 18, 0, 0, 0));
    CHECK(!InsideShape(G::Nova, 18, 5.5f, 0, 0));    // safe band
    CHECK(!InsideShape(G::Spiral, 30, 0, 0, 0));
    CHECK(InsideShape(G::Checkers, 25, 0, 0, 0));
    CHECK(!InsideShape(G::Checkers, 25, 5, 0, 0));
    CHECK(!InsideShape(G::Cross, 30, 10, 0, 0));
    CHECK(InsideShape(G::Meteors, 32, 0, 0, 0));
}

TEST(groundshapes_every_targeted_shape_covers_its_target)
{
    // Shapes placed on the player hit a player who does not move; cone / lane / half-moon reach a target in front.
    for (GroundShape g : { GroundShape::Circle, GroundShape::Square, GroundShape::Triangle, GroundShape::Checkers, GroundShape::Cross, GroundShape::Meteors })
        CHECK(InsideShape(g, 12, 0, 0, 0.5f));
    for (GroundShape g : { GroundShape::Cone, GroundShape::Lane })
        CHECK(InsideShape(g, 20, 14, 0, 0.5f));
}

TEST(groundshapes_hit_margin_and_art_index)
{
    CHECK(std::fabs(ShapeHitMargin(16, 95) - 0.4f) < 0.001f);
    CHECK(std::fabs(ShapeHitMargin(40, 95) - 0.5f) < 0.001f);   // never more than half a yard
    CHECK(std::fabs(ShapeHitMargin(40, 100)) < 0.001f);
    CHECK_EQ(ShapeArtIndex(GroundShape::Circle, false), 0);
    CHECK_EQ(ShapeArtIndex(GroundShape::Meteors, true), 21);
    CHECK_EQ(PoolArtIndex(0), 22);
    CHECK_EQ(PoolArtIndex(5), 27);
}

// --- m44-shape-fill ---
TEST(groundshapes_fill_kinds_match_client_art)
{
    int const n = GroundSampleGrid;
    int kind = 0;
    for (auto const& smp : GroundFillSamples)
    {
        int wrong = 0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
            {
                float const d = FillDistance(FillKind(kind), 20.0f, (float(i) / float(n - 1) * 4.0f - 2.0f) * 20.0f, (float(j) / float(n - 1) * 4.0f - 2.0f) * 20.0f);
                if (std::fabs(d) > 0.01f && (d < 0.0f) != (smp.rows[i][j] == '#'))
                    ++wrong;
            }
        CHECK_EQ(wrong, 0);
        ++kind;
    }
    CHECK_EQ(kind, 9);
}

TEST(groundshapes_fill_covers_exactly_the_shape)
{
    // The full-grown pieces together = the outline: no red on a safe spot, no gap where it hits.
    for (int g = 0; g < 11; ++g)
    {
        std::vector<FillPiece> const pieces = FillPieces(GroundShape(g), 20.0f);
        int wrong = 0;
        for (float x = -40.0f; x <= 40.0f; x += 0.25f)
            for (float y = -40.0f; y <= 40.0f; y += 0.25f)
            {
                float const d = ShapeDistance(GroundShape(g), 20.0f, x, y);
                float f = 1e6f;
                for (FillPiece const& p : pieces)
                    f = std::min(f, FillDistance(p.kind, p.size, x - p.x, y - p.y));
                if (std::fabs(d) > 0.02f && (d < 0.0f) != (f < 0.0f))
                    ++wrong;
            }
        CHECK_EQ(wrong, 0);
    }
}

TEST(groundshapes_height_slice)
{
    CHECK(WithinHeight(100, 102.4f, 2.5f));
    CHECK(WithinHeight(100, 97.6f, 2.5f));
    CHECK(!WithinHeight(100, 103, 2.5f));
    CHECK(!WithinHeight(100, 97, 2.5f));
    CHECK(WithinHeight(100, 150, 0));   // 0 = no limit
}

TEST(groundshapes_visual_steps)
{
    CHECK_EQ(OutlineVisual(0, 0), -1);
    CHECK_EQ(OutlineVisual(0, 1), 0);
    CHECK_EQ(OutlineVisual(3, 75), 3 + 28 * 14);
    CHECK_EQ(OutlineVisual(27, 100), 559);
    CHECK_EQ(FillVisual(0, 0, 5000), -1);
    CHECK_EQ(FillVisual(0, 10, 0), 560);
    int const pn = int(sizeof(GroundFillPcts) / sizeof(int)), tn = int(sizeof(GroundFillMs) / sizeof(uint32_t));
    for (int t = 0; t < tn; ++t)
        for (int p = 0; p < pn; ++p)
            CHECK_EQ(FillVisual(23, GroundFillPcts[p], GroundFillMs[t]), 560 + 23 + 24 * (p + pn * t));
    CHECK_EQ(FillVisual(23, 100, 60000), GroundBarFirst - 1);
    CHECK_EQ(FillVisual(0, 27, 3550), FillVisual(0, 25, 3400));   // nearest strength, never later than the cast
    CHECK_EQ(FillVisual(0, 25, 900), FillVisual(0, 25, 0));
}
