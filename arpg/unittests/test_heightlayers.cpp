// m58-terrain-layers: which slices of ground a shape is drawn on.
#include "TestHarness.h"
#include "HeightLayers.h"

#include <algorithm>
#include <cmath>

using namespace Arpg::Core;

namespace
{
    // Ground z = f(x, y) everywhere.
    template <class F> HeightField Field(GroundShape s, float size, F f)
    {
        LocalBox const b = ShapeBox(s, size);
        return HeightField(b, FieldStep(b), 4.0f, f(0.0f, 0.0f), -20.0f, 20.0f, [f](float x, float y, float from, float& z)
        {
            z = f(x, y);
            return z <= from;
        });
    }
    std::vector<float> Layers(GroundShape s, float size, HeightField const& f)
    {
        float lo = 0, hi = 0;
        if (!PieceHeights(f, ShapeBox(s, size), 0, 0, 0, [&](float x, float y) { return ShapeDistance(s, size, x, y); }, lo, hi))
            return {};
        return LayerHeights(lo, hi, 3.3f, -8.25f, 8.25f);
    }
}

// The box holds the whole shape, or a corner would get no ground heights.
TEST(heightlayers_boxes_hold_the_shapes)
{
    for (int g = 0; g <= int(GroundShape::Wall); ++g)
    {
        LocalBox const b = ShapeBox(GroundShape(g), 20.0f);
        int out = 0;
        for (float x = -45; x <= 45; x += 0.25f)
            for (float y = -45; y <= 45; y += 0.25f)
                if (ShapeDistance(GroundShape(g), 20.0f, x, y) < 0 && (x < b.x0 - 0.01f || x > b.x1 + 0.01f || std::fabs(y) > b.yh + 0.01f))
                    ++out;
        CHECK_EQ(out, 0);
    }
    for (int k = 0; k <= int(FillKind::Rings); ++k)
    {
        LocalBox const b = FillBox(FillKind(k), 20.0f);
        int out = 0;
        for (float x = -45; x <= 45; x += 0.25f)
            for (float y = -45; y <= 45; y += 0.25f)
                if (FillDistance(FillKind(k), 20.0f, x, y) < 0 && (x < b.x0 - 0.01f || x > b.x1 + 0.01f || std::fabs(y) > b.yh + 0.01f))
                    ++out;
        CHECK_EQ(out, 0);
    }
}

TEST(heightlayers_flat_ground_is_one_layer)
{
    std::vector<float> const z = Layers(GroundShape::Checkers, 78.0f, Field(GroundShape::Checkers, 78.0f, [](float, float) { return 5.0f; }));
    CHECK_EQ(int(z.size()), 1);
    CHECK_NEAR(z[0], 5.0f, 0.01f);
}

// A slope: slices without gaps from the lowest to the highest ground of the shape, never beyond the limit.
TEST(heightlayers_slope_is_covered)
{
    for (float slope : { 0.1f, 0.3f, 0.6f, 1.0f, 1.5f })
    {
        std::vector<float> const z = Layers(GroundShape::Circle, 30.0f, Field(GroundShape::Circle, 30.0f, [=](float x, float) { return slope * x; }));
        CHECK(!z.empty());
        for (size_t i = 1; i < z.size(); ++i)
            CHECK_NEAR(z[i] - z[i - 1], 3.3f, 0.001f);
        float const top = std::min(15.0f * slope, 8.25f);
        CHECK(z.back() + 1.65f >= top - 0.5f && z.front() - 1.65f <= -top + 0.5f);
        CHECK(int(z.size()) <= 5);
    }
}

// A 3 yd bump beside the shape's middle, the case that made fights trivial: covered.
TEST(heightlayers_bump)
{
    std::vector<float> const z = Layers(GroundShape::Circle, 20.0f, Field(GroundShape::Circle, 20.0f,
        [](float x, float y) { return std::max(0.0f, 4.0f - std::hypot(x - 6.0f, y)); }));
    CHECK_EQ(int(z.size()), 2);
    CHECK(z.back() + 1.65f >= 3.0f);
}

// A bridge: the drop beside it is not the shape's ground; a wall higher than climb stops the walk.
TEST(heightlayers_bridge_and_wall)
{
    HeightField const bridge = Field(GroundShape::Circle, 30.0f, [](float, float y) { return std::fabs(y) < 5.0f ? 0.0f : -7.0f; });
    CHECK_EQ(int(Layers(GroundShape::Circle, 30.0f, bridge).size()), 1);
    float z = 0;
    CHECK(bridge.At(10, 0, z));
    CHECK(!bridge.At(0, 10, z));
    HeightField const wall = Field(GroundShape::Circle, 30.0f, [](float x, float) { return x < 5.0f ? 0.0f : 7.0f; });
    CHECK(!wall.At(12, 0, z));
}

// A small piece of a big shape has its own height: one slice even far up the slope.
TEST(heightlayers_small_piece_follows)
{
    HeightField const f = Field(GroundShape::Checkers, 40.0f, [](float x, float) { return 0.4f * x; });
    for (FillPiece const& p : FillPieces(GroundShape::Checkers, 40.0f))
    {
        float lo = 0, hi = 0;
        CHECK(PieceHeights(f, FillBox(p.kind, p.size), p.x, p.y, p.angle, [&](float x, float y) { return FillDistance(p.kind, p.size, x, y); }, lo, hi));
        std::vector<float> const z = LayerHeights(lo, hi, 3.3f, -8.25f, 8.25f);
        CHECK_EQ(int(z.size()), 1);
        CHECK_NEAR(z[0], 0.4f * p.x, 0.1f);
    }
}

TEST(heightlayers_limits)
{
    CHECK(LayerHeights(9, 12, 3.3f, -8.25f, 8.25f).empty());
    CHECK_EQ(int(LayerHeights(-30, 30, 3.3f, -8.25f, 8.25f).size()), 5);
    CHECK_EQ(int(LayerHeights(0, 3.2f, 3.3f, -8.25f, 8.25f).size()), 1);
}
