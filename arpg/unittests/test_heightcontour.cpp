// m45-height-contour: the line where a ground shape stops because of the height.
#include "TestHarness.h"
#include "HeightContour.h"

#include <cmath>

using namespace Arpg::Core;

#include "ground_shape_samples.inc"

namespace
{
    float Total(std::vector<ContourPiece> const& v, float t)
    {
        float s = 0.0f;
        for (auto const& p : v)
            s += float(BarAspects[p.aspect]) * t;
        return s;
    }
}

TEST(heightcontour_flat_ground_has_none)
{
    CHECK_EQ(HeightContour(GroundShape::Circle, 40, 2.5f, 0.4f, 1, 40, [](float, float) { return 0.0f; }).size(), size_t(0));
    CHECK_EQ(HeightContour(GroundShape::Nova, 18, 2.5f, 0.4f, 1, 40, [](float x, float) { return x * 0.05f; }).size(), size_t(0));
    CHECK_EQ(HeightContour(GroundShape::Circle, 40, 0, 0.4f, 1, 40, [](float x, float) { return x; }).size(), size_t(0));   // no limit
}

TEST(heightcontour_slope_gives_two_straight_lines)
{
    // Rises 1 yd every 2 yd: 2.5 yd are reached 5 yd ahead (up) and 5 yd behind (down).
    auto v = HeightContour(GroundShape::Circle, 20, 2.5f, 0.4f, 1, 40, [](float x, float) { return x * 0.5f; });
    CHECK(!v.empty() && v.size() <= 20);
    for (auto const& p : v)
    {
        CHECK(std::fabs(std::fabs(p.x) - 5.0f) < 0.15f);
        CHECK(std::fabs(std::cos(p.angle)) < 0.1f);          // across the slope
    }
    CHECK(std::fabs(Total(v, 0.4f) - 2.0f * 17.3f) < 2.0f);  // both lines from edge to edge of the circle, without gaps
}

TEST(heightcontour_thin_line_needs_few_pieces)
{
    // 0.1 yd (the default): long bars, so both lines fit well under the limit of 40.
    auto v = HeightContour(GroundShape::Circle, 40, 2.5f, 0.1f, 1, 40, [](float x, float) { return x * 0.5f; });
    CHECK(v.size() <= 24);
    CHECK(std::fabs(Total(v, 0.1f) - 2.0f * 38.7f) < 1.5f);
    // A bumpy round hill in the biggest rings' size still gets nearly its whole line.
    auto h = HeightContour(GroundShape::Circle, 65, 2.5f, 0.1f, 1, 40, [](float x, float y) { return std::hypot(x, y) * 0.125f; });
    CHECK(int(h.size()) <= 40);
    CHECK(std::fabs(Total(h, 0.1f) - 125.7f) < 6.0f);
}

TEST(heightcontour_round_hill_follows_the_curve)
{
    auto v = HeightContour(GroundShape::Circle, 40, 2.5f, 0.4f, 1, 60, [](float x, float y) { return std::hypot(x, y) * 0.25f; });
    for (auto const& p : v)
        CHECK(std::fabs(std::hypot(p.x, p.y) - 10.0f) < 0.4f);
    CHECK(std::fabs(Total(v, 0.4f) - 62.8f) < 3.0f);         // closed ring
}

TEST(heightcontour_no_line_at_walls_and_ledges)
{
    CHECK_EQ(HeightContour(GroundShape::Square, 30, 2.5f, 0.4f, 1, 40, [](float x, float) { return x > 3.3f ? 20.0f : 0.0f; }).size(), size_t(0));
    CHECK_EQ(HeightContour(GroundShape::Square, 30, 2.5f, 0.4f, 1, 40, [](float x, float) { return x > 3.3f ? -9.0f : 0.0f; }).size(), size_t(0));
}

TEST(heightcontour_stays_inside_every_shape_and_under_the_limit)
{
    for (int g = 0; g < 11; ++g)
        for (int most : { 5, 40 })
        {
            auto v = HeightContour(GroundShape(g), 25, 1.0f, 0.4f, 1, most,
                [](float x, float y) { return 2.0f * std::sin(x * 0.35f) + 1.5f * std::cos(y * 0.3f + x * 0.1f); });
            CHECK(!v.empty());
            CHECK(int(v.size()) <= most);
            for (auto const& p : v)
                if (most == 40)
                    CHECK(ShapeDistance(GroundShape(g), 25, p.x, p.y) < 0.6f);
        }
}

TEST(heightcontour_visual_numbers_match_the_client_patch)
{
    int const n = int(sizeof(GroundBars) / sizeof(int));
    CHECK_EQ(n, 8);
    for (int i = 0; i < n; ++i)
        CHECK_EQ(GroundBars[i], BarAspects[i]);
    CHECK_EQ(BarVisual(0, 0, 10), GroundBarFirst);
    CHECK_EQ(BarVisual(7, 7, 100), GroundVisuals - 1);
    CHECK_EQ(BarVisual(0, 0, 0), -1);
}
