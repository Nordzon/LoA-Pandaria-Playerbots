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
    auto c = ShapeCircles(GroundShape::Checkers, 78);   // 13 x 13 cells of 6 yd
    CHECK_EQ(c.size(), size_t(85));
    CHECK(InsideCircles(c, 0, 0));      // centre cell dark
    CHECK(!InsideCircles(c, 6, 0));     // next cell light
    CHECK(InsideCircles(c, 6, 6));      // diagonal dark
    CHECK(InsideCircles(c, 36, 36));    // corner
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
    CHECK(sp.size() > 60u && sp.size() < 185u);
    CHECK(InsideCircles(sp, 0, 0));             // the legs meet on the player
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
    auto mt = ShapeCircles(GroundShape::Meteors, 72);
    CHECK_EQ(mt.size(), size_t(37));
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
    CHECK(InsideShape(G::Spiral, 60, 0, 0, 0.5f));
    CHECK(!InsideShape(G::Spiral, 60, 11.4f, 9.6f, 0));   // inside a loop
    CHECK(InsideShape(G::Checkers, 78, 0, 0, 0));
    CHECK(!InsideShape(G::Checkers, 78, 6, 0, 0));
    CHECK(!InsideShape(G::Cross, 30, 10, 0, 0));
    CHECK(InsideShape(G::Meteors, 32, 0, 0, 0));
}

TEST(groundshapes_every_targeted_shape_covers_its_target)
{
    // Shapes placed on the player hit a player who does not move; cone / lane / half-moon reach a target in front.
    for (GroundShape g : { GroundShape::Circle, GroundShape::Square, GroundShape::Triangle, GroundShape::Checkers, GroundShape::Cross, GroundShape::Meteors, GroundShape::Spiral, GroundShape::DoubleCross })
        CHECK(InsideShape(g, 24, 0, 0, 0.5f));
    for (GroundShape g : { GroundShape::Cone, GroundShape::Lane, GroundShape::Cones, GroundShape::Triangles })
        CHECK(InsideShape(g, 20, 14, 0, 0.5f));
}

// m53-bigger-ground-shapes: nobody can run off these during the cast (7 yd/s: 35 yd in 5 s; small skill 60 % size, 17.5 yd in
// 2.5 s), and a safe spot is always a few yards from the middle.
TEST(groundshapes_m53_too_big_to_leave_but_safe_spots_near)
{
    struct { GroundShape shape; float size, run, nearest; } const cases[] = {
        { GroundShape::Checkers, 78, 35, 4 }, { GroundShape::Checkers, 78 * 0.6f, 17.5f, 3 },
        { GroundShape::Meteors, 72, 33, 5 }, { GroundShape::Meteors, 72 * 0.6f, 17.5f, 3.5f } };
    for (auto const& c : cases)
    {
        bool safeNear = false;
        for (int i = 0; i < 64; ++i)
        {
            float const a = 0.0981748f * float(i);
            safeNear = safeNear || ShapeDistance(c.shape, c.size, std::cos(a) * c.nearest, std::sin(a) * c.nearest) > 0.4f;
        }
        CHECK(safeNear);
        // Something is still hit further out than the run.
        bool hitFar = false;
        for (int i = 0; i < 720 && !hitFar; ++i)
            hitFar = InsideShape(c.shape, c.size, std::cos(0.00872665f * float(i)) * c.run, std::sin(0.00872665f * float(i)) * c.run, 0.3f);
        CHECK(hitFar);
    }
    // Six cones: aimed straight ahead and every 60 degrees, free between them.
    for (int k = 0; k < 6; ++k)
    {
        float const a = 1.0471976f * float(k), b = a + 0.5235988f;
        CHECK(InsideShape(GroundShape::Cones, 20, std::cos(a) * 10, std::sin(a) * 10, 0.5f));
        CHECK(ShapeDistance(GroundShape::Cones, 20, std::cos(b) * 10, std::sin(b) * 10) > 1.5f);
    }
    CHECK(InsideShape(GroundShape::Cones, 18, 0.7f, 0.3f, 0.5f));   // inside the monster is not safe
    // Double cross: hit all around next to the monster, a gap between two arms further out.
    for (int i = 0; i < 64; ++i)
        CHECK(InsideShape(GroundShape::DoubleCross, 30, std::cos(0.0981748f * float(i)) * 3.5f, std::sin(0.0981748f * float(i)) * 3.5f, 0.0f));
    CHECK(ShapeDistance(GroundShape::DoubleCross, 30, std::cos(0.3926991f) * 10, std::sin(0.3926991f) * 10) > 1.0f);
}

// m55: four triangles, tips at the monster, one straight ahead; free between them; the drawn pieces are the hit area.
TEST(groundshapes_m55_four_triangles)
{
    float const s = 26, h = 0.7853982f;
    for (int k = 0; k < 4; ++k)
        for (float r : { 5.0f, 12.0f, 28.0f })
        {
            float const a = 1.5707963f * float(k);
            CHECK(InsideShape(GroundShape::Triangles, s, std::cos(a) * r, std::sin(a) * r, 0.5f));
            CHECK(ShapeDistance(GroundShape::Triangles, s, std::cos(a + h) * r, std::sin(a + h) * r) > 1.0f);
            CHECK(ShapeDistance(GroundShape::Triangles, s * 0.6f, std::cos(a + h) * r, std::sin(a + h) * r) > 1.0f);
        }
    CHECK(InsideShape(GroundShape::Triangles, s * 0.6f, 0.7f, 0.7f, 0.4f));   // inside the monster is not safe
    CHECK(InsideShape(GroundShape::Triangles, s * 0.6f, 17.5f, 0, 0.5f));     // small: no running straight out in 2.5 s
    std::vector<OutlinePiece> const o = OutlinePieces(GroundShape::Triangles, s);
    std::vector<FillPiece> const f = FillPieces(GroundShape::Triangles, s);
    CHECK_EQ(o.size(), size_t(5));
    CHECK_EQ(f.size(), size_t(5));
    int wrong = 0;
    for (float x = -38; x <= 38; x += 0.7f)
        for (float y = -38; y <= 38; y += 0.7f)
        {
            float od = 1e6f, fd = 1e6f;
            for (OutlinePiece const& p : o)
            {
                float const c = std::cos(p.angle), n = std::sin(p.angle), dx = x - p.x, dy = y - p.y;
                od = std::min(od, ShapeDistance(p.shape, p.size, dx * c + dy * n, dy * c - dx * n));
            }
            for (FillPiece const& p : f)
            {
                float const c = std::cos(p.angle), n = std::sin(p.angle), dx = x - p.x, dy = y - p.y;
                fd = std::min(fd, FillDistance(p.kind, p.size, dx * c + dy * n, dy * c - dx * n));
            }
            float const d = ShapeDistance(GroundShape::Triangles, s, x, y);
            if (std::fabs(d - od) > 0.01f || std::fabs(d - fd) > 0.01f)
                ++wrong;
        }
    CHECK_EQ(wrong, 0);
    CHECK_EQ(ShapeArtIndex(GroundShape::Triangles, true), ShapeArtIndex(GroundShape::Triangle, true));
}

// m72: two waves of six cones; a threat at every range, with a way out that can be run in time (7 yd/s).
TEST(groundshapes_starburst_two_waves)
{
    float const pi = 3.14159265f;
    auto hit = [&](float size, float r, float a, int wave) {
        float const t = a - (wave == 2 ? StarburstTurn : 0.0f);
        return InsideShape(GroundShape::Starburst, size, std::cos(t) * r, std::sin(t) * r, 0.5f); };
    for (float dist : { 3.0f, 8.0f, 15.0f, 25.0f, 35.0f, 40.0f })
    {
        float const size = StarburstSize(dist, 20, 30);
        CHECK(hit(size, dist, 0, 1));                                   // standing still is hit
        CHECK(hit(size, dist + 18, 0, 1));                              // running straight back does not help
        // The nearest safe spot of wave 1 can be reached in 3.4 s (level 90) and is hit by wave 2; from there the next in 2.5 s.
        auto nearest = [&](float fr, float fa, int wave, float& br, float& ba) {
            float best = 1e6f;
            for (float r = 0.5f; r < 65; r += 0.5f)
                for (float a = -pi; a < pi; a += 0.02f)
                {
                    float const d = std::hypot(std::cos(a) * r - std::cos(fa) * fr, std::sin(a) * r - std::sin(fa) * fr);
                    if (d < best && !hit(size, r, a, wave)) { best = d; br = r; ba = a; }
                }
            return best; };
        float r1, a1, r2, a2;
        CHECK(nearest(dist, 0, 1, r1, a1) < 7.0f * 2.9f);
        CHECK(nearest(dist, 0, 1, r1, a1) > 1.8f);
        float const gapR = std::max(r1, 10.0f);
        CHECK(!hit(size, gapR, pi / 6, 1));                             // the middle of a gap is safe first ...
        CHECK(hit(size, gapR, pi / 6, 2));                              // ... and hit by the second wave
        CHECK(nearest(gapR, pi / 6, 2, r2, a2) < 7.0f * 2.0f);
    }
    CHECK(hit(30, 8, pi / 6, 1));                                       // next to the monster there is no gap
    CHECK(hit(30, 8, pi / 6, 2));
    CHECK_EQ(OutlinePieces(GroundShape::Starburst, 30).size(), size_t(7));
    CHECK_EQ(FillPieces(GroundShape::Starburst, 30).size(), size_t(7));
    CHECK_EQ(ShapeArtIndex(GroundShape::Starburst, true), ShapeArtIndex(GroundShape::Cone, true));
}

// m72: beams, beams across, grid, each centred on the player: hit when standing, a gap within a short run, no way around.
TEST(groundshapes_crossfire)
{
    float const s = 45;
    for (GroundShape g : { GroundShape::Beams, GroundShape::Grid })
    {
        CHECK(InsideShape(g, s, 0, 0, 0.5f));
        CHECK(InsideShape(g, s, 20, 0, 0.5f));                      // along the beam: 2.5 s of running do not get you out
        float best = 1e6f;
        for (float x = -30; x <= 30; x += 0.25f)
            for (float y = -30; y <= 30; y += 0.25f)
            {
                float const d = ShapeDistance(g, s, x, y);
                if (d > 0.5f)
                    best = std::min(best, std::hypot(x, y));
                float art = 1e6f, fill = 1e6f;                      // the pieces drawn are the area that hits
                for (OutlinePiece const& o : OutlinePieces(g, s))
                {
                    float const dx = x - o.x, dy = y - o.y, c = std::cos(o.angle), n = std::sin(o.angle);
                    art = std::min(art, ShapeDistance(o.shape, o.size, dx * c + dy * n, -dx * n + dy * c));
                }
                for (FillPiece const& o : FillPieces(g, s))
                {
                    float const dx = x - o.x, dy = y - o.y, c = std::cos(o.angle), n = std::sin(o.angle);
                    fill = std::min(fill, FillDistance(o.kind, o.size, dx * c + dy * n, -dx * n + dy * c));
                }
                CHECK(std::fabs(d - art) < 0.01f && std::fabs(d - fill) < 0.01f);
            }
        CHECK(best > 4.5f);
        CHECK(best < 3.5f * 2.3f);                                  // reachable in 2.5 s even at half speed
    }
    CHECK(!InsideShape(GroundShape::Beams, s, 0, 7.5f, 0.5f));      // the gap of the beams ...
    CHECK(InsideShape(GroundShape::Grid, s, 0, 7.5f, 0.5f));        // ... is not enough in the grid
    CHECK(!InsideShape(GroundShape::Grid, s, 7.5f, 7.5f, 0.5f));
    CHECK_EQ(OutlinePieces(GroundShape::Beams, s).size(), size_t(3));
    CHECK_EQ(FillPieces(GroundShape::Grid, s).size(), size_t(6));
    CHECK_EQ(ShapeArtIndex(GroundShape::Grid, true), ShapeArtIndex(GroundShape::Lane, true));
}

TEST(groundshapes_hit_margin_and_art_index)
{
    CHECK(std::fabs(ShapeHitMargin(16, 95) - 0.4f) < 0.001f);
    CHECK(std::fabs(ShapeHitMargin(40, 95) - 0.5f) < 0.001f);   // never more than half a yard
    CHECK(std::fabs(ShapeHitMargin(40, 100)) < 0.001f);
    CHECK_EQ(ShapeArtIndex(GroundShape::Circle, false), 0);
    CHECK_EQ(ShapeArtIndex(GroundShape::Meteors, true), 21);
    CHECK_EQ(ShapeArtIndex(GroundShape::Cones, false), ShapeArtIndex(GroundShape::Cone, false));
    CHECK_EQ(ShapeArtIndex(GroundShape::DoubleCross, true), ShapeArtIndex(GroundShape::Cross, true));
    CHECK_EQ(OutlinePieces(GroundShape::Cones, 20).size(), size_t(7));
    CHECK_EQ(OutlinePieces(GroundShape::DoubleCross, 20).size(), size_t(2));
    CHECK_EQ(OutlinePieces(GroundShape::Nova, 20).size(), size_t(1));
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
    for (int g = 0; g < 13; ++g)
    {
        std::vector<FillPiece> const pieces = FillPieces(GroundShape(g), 20.0f);
        int wrong = 0;
        for (float x = -40.0f; x <= 40.0f; x += 0.25f)
            for (float y = -40.0f; y <= 40.0f; y += 0.25f)
            {
                float const d = ShapeDistance(GroundShape(g), 20.0f, x, y);
                float f = 1e6f;
                for (FillPiece const& p : pieces)
                {
                    float const dx = x - p.x, dy = y - p.y, ca = std::cos(p.angle), sa = std::sin(p.angle);
                    f = std::min(f, FillDistance(p.kind, p.size, dx * ca + dy * sa, -dx * sa + dy * ca));
                }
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
