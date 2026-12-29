#include "GroundShapes.h"

#include <algorithm>
#include <cmath>

namespace Arpg::Core
{
    bool GroundShapeFromName(std::string const& n, GroundShape& out)
    {
        if (n == "circle") out = GroundShape::Circle;
        else if (n == "cone") out = GroundShape::Cone;
        else if (n == "square") out = GroundShape::Square;
        else if (n == "triangle") out = GroundShape::Triangle;
        else if (n == "nova") out = GroundShape::Nova;
        else if (n == "checkers") out = GroundShape::Checkers;
        else if (n == "x" || n == "cross") out = GroundShape::Cross;
        else if (n == "spiral") out = GroundShape::Spiral;
        else if (n == "lane") out = GroundShape::Lane;
        else if (n == "halfmoon") out = GroundShape::HalfMoon;
        else if (n == "meteors") out = GroundShape::Meteors;
        else if (n == "cones") out = GroundShape::Cones;
        else if (n == "doublex") out = GroundShape::DoubleCross;
        else if (n == "triangles") out = GroundShape::Triangles;
        else if (n == "wall") out = GroundShape::Wall;
        else if (n == "starburst") out = GroundShape::Starburst;
        else if (n == "beams") out = GroundShape::Beams;
        else if (n == "grid") out = GroundShape::Grid;
        else return false;
        return true;
    }

    namespace
    {
        int const Board = 13;        // checkers: cells per side (odd, so the middle one is dark)
        int const Impacts = 37;      // meteors
        int const ConeCount = 6;     // cones
        float const ConesDisc = 0.1f;   // radius of the disc in the middle of the cones / triangles
        int const TriangleCount = 4;       // triangles
        float const TriangleOut = 0.8f;    // their middles: as far out as a tip reaches, so the tips meet at (0,0)
        int const WallCount = 12;          // wall: blocks, turned towards the middle, touching halfway out
        float const WallOut = 0.5f, WallHalf = 0.134f;
        float const BeamPitch = 1.0f / 3.0f, BeamBack = 0.515f;   // beams: from middle to middle; a lane starts at its end, not its middle
        float const LegHalf = 0.025f;
        // m53 spiral (owner's drawing 2026-12-26): one leg from the middle out, with a loop; the other three are quarter turns.
        float const Leg[][2] = {
            { 0.0000f, 0.0000f }, { 0.0163f, 0.0069f }, { 0.0400f, 0.0150f }, { 0.0672f, 0.0187f }, { 0.1000f, 0.0250f }, { 0.1430f, 0.0395f }, { 0.1850f, 0.0600f },
            { 0.2162f, 0.0881f }, { 0.2375f, 0.1175f }, { 0.2453f, 0.1413f }, { 0.2425f, 0.1625f }, { 0.2300f, 0.1841f }, { 0.2100f, 0.2000f }, { 0.1820f, 0.2055f },
            { 0.1550f, 0.2000f }, { 0.1362f, 0.1806f }, { 0.1310f, 0.1500f }, { 0.1515f, 0.1036f }, { 0.1850f, 0.0600f }, { 0.2231f, 0.0405f }, { 0.2650f, 0.0325f },
            { 0.3075f, 0.0303f }, { 0.3500f, 0.0350f }, { 0.3909f, 0.0459f }, { 0.4300f, 0.0625f }, { 0.4700f, 0.0880f }, { 0.5000f, 0.1100f } };
        int const LegPoints = int(sizeof(Leg) / sizeof(Leg[0]));

        // Middle of impact i, for size 1: the first one on (0,0), the others spread like sunflower seeds, never touching.
        void Impact(int i, float& x, float& y)
        {
            float const r = i ? 0.0775f * std::sqrt(float(i) + 2.0f) : 0.0f, a = float(i) * 2.39996f;
            x = std::cos(a) * r;
            y = std::sin(a) * r;
        }
        bool Dark(int i, int j) { return (i + j) % 2 == 0; }
        float Cell(int i) { return float(i - Board / 2) / float(Board); }
    }

    std::vector<GroundCircle> ShapeCircles(GroundShape shape, float s)
    {
        std::vector<GroundCircle> out;
        float const pi = 3.14159265f;
        switch (shape)
        {
            case GroundShape::Circle:
                out.push_back({ 0, 0, s * 0.5f });
                break;
            case GroundShape::Cone:   // 4 overlapping circles growing away from the caster
            {
                float const c[] = { 0.15f, 0.37f, 0.63f, 0.92f }, r[] = { 0.10f, 0.15f, 0.20f, 0.25f };
                for (int i = 0; i < 4; ++i)
                    out.push_back({ c[i] * s, 0, r[i] * s });
                break;
            }
            case GroundShape::Square:   // 4 circles at the quarter points; radius covers the middle
                for (int i = 0; i < 4; ++i)
                    out.push_back({ (i & 1 ? 0.25f : -0.25f) * s, (i & 2 ? 0.25f : -0.25f) * s, 0.40f * s });   // 95% of it still covers the middle
                break;
            case GroundShape::Triangle:   // 3 circles on the corners, pointing forward, overlapping in the middle
                for (int i = 0; i < 3; ++i)
                {
                    float const a = 2.0f * pi * float(i) / 3.0f;
                    out.push_back({ std::cos(a) * 0.3f * s, std::sin(a) * 0.3f * s, 0.34f * s });   // 95% still overlaps the middle
                }
                break;
            case GroundShape::Nova:   // a centre circle (catches melee) and four rings of circles; safe bands between
            {
                float const rs = s * 0.08f;
                out.push_back({ 0, 0, s * 0.22f });   // owner 2026-11-30: radius 4 at size 18
                // Owner 2026-12-06: two more rings outside (gaps between), so standing back (ranged) is not safe either. The
                // outer rings use 1.5x bigger circles: fewer markers, a slightly wider band.
                for (float R : { s * 0.45f, s * 0.9f, s * 1.35f, s * 1.8f })
                {
                    float const r = R > s ? rs * 1.5f : rs;
                    int const n = int(std::ceil(2.0f * pi * R / (1.5f * r)));
                    for (int i = 0; i < n; ++i)
                    {
                        float const a = 2.0f * pi * float(i) / float(n);
                        out.push_back({ std::cos(a) * R, std::sin(a) * R, r });
                    }
                }
                break;
            }
            case GroundShape::Checkers:   // 13x13 board centred on (0,0): a circle on each dark cell, light cells stay safe
                for (int i = 0; i < Board; ++i)
                    for (int j = 0; j < Board; ++j)
                        if (Dark(i, j))
                            out.push_back({ Cell(i) * s, Cell(j) * s, 0.6f * s / float(Board) });
                break;
            case GroundShape::Cross:   // five X's in an X (owner 2026-12-06: "X X / X / X X", twice as long): one through (0,0),
            {                          // one on each corner (+-s/2, +-s/2); each X = two diagonals of small overlapping circles
                float const rs = s * 0.06f, half = s * 0.35f, step = 1.5f * rs;
                float const corner = s * 0.5f;
                float const centres[5][2] = { { 0, 0 }, { corner, corner }, { corner, -corner }, { -corner, corner }, { -corner, -corner } };
                for (auto const& c : centres)
                    for (float d = -half; d <= half + 0.001f; d += step)
                    {
                        float const k = d * 0.70710678f;
                        out.push_back({ c[0] + k, c[1] + k, rs });
                        if (std::fabs(d) > 0.001f)
                            out.push_back({ c[0] + k, c[1] - k, rs });
                    }
                break;
            }
            case GroundShape::Spiral:   // 4 looping legs: circles along each
            {
                float const rs = s * LegHalf, step = 1.6f * rs;
                out.push_back({ 0, 0, rs });
                float left = step;
                for (int i = 1; i < LegPoints; ++i)
                {
                    float const ax = Leg[i - 1][0] * s, ay = Leg[i - 1][1] * s, dx = Leg[i][0] * s - ax, dy = Leg[i][1] * s - ay;
                    float const len = std::hypot(dx, dy);
                    for (; left <= len; left += step)
                    {
                        float const x = ax + dx * left / len, y = ay + dy * left / len;
                        out.push_back({ x, y, rs });
                        out.push_back({ -y, x, rs });
                        out.push_back({ -x, -y, rs });
                        out.push_back({ y, -x, rs });
                    }
                    left -= len;
                }
                break;
            }
            case GroundShape::Lane:   // overlapping circles of radius 3 every 4 yd along +x
                for (float x = 3.0f; x <= s; x += 4.0f)
                    out.push_back({ x, 0, 3.0f });
                break;
            case GroundShape::HalfMoon:   // half disc in front: arcs of circles filling 0..size/2, front side only
            {
                float const R = s * 0.5f, rs = std::max(1.5f, s * 0.07f);
                out.push_back({ rs * 0.5f, 0, rs });
                for (float r = 1.5f * rs; r <= R; r += 1.4f * rs)
                {
                    int const n = std::max(3, int(std::ceil(pi * r / (1.3f * rs))));
                    for (int i = 0; i <= n; ++i)
                    {
                        float const a = -pi / 2.0f + pi * float(i) / float(n);
                        out.push_back({ std::cos(a) * r, std::sin(a) * r, rs });
                    }
                }
                break;
            }
            case GroundShape::Meteors:   // 37 small impacts over the whole area, one on the centre; safe spots between them
                for (int i = 0; i < Impacts; ++i)
                {
                    float x, y;
                    Impact(i, x, y);
                    out.push_back({ x * s, y * s, 0.05f * s });
                }
                break;
            case GroundShape::Starburst:
            case GroundShape::Cones:   // six cones, the first along +x
                out.push_back({ 0, 0, shape == GroundShape::Starburst ? StarburstDisc : ConesDisc * s });
                for (int k = 0; k < ConeCount; ++k)
                {
                    float const a = 2.0f * pi * float(k) / float(ConeCount), c = std::cos(a), n = std::sin(a);
                    for (GroundCircle const& g : ShapeCircles(GroundShape::Cone, s))
                        out.push_back({ g.x * c, g.x * n, g.r });
                }
                break;
            case GroundShape::Beams:
            case GroundShape::Grid:
                for (int k = -1; k <= 1; ++k)
                    for (int i = -3; i <= 3; ++i)
                    {
                        float const along = float(i) * 0.138f * s, across = float(k) * BeamPitch * s;
                        out.push_back({ along, across, 0.1f * s });
                        if (shape == GroundShape::Grid)
                            out.push_back({ across, along, 0.1f * s });
                    }
                break;
            case GroundShape::Wall:
                for (int k = 0; k < WallCount; ++k)
                {
                    float const a = 2.0f * pi * float(k) / float(WallCount);
                    out.push_back({ std::cos(a) * WallOut * s, std::sin(a) * WallOut * s, WallHalf * s });
                }
                break;
            case GroundShape::Triangles:
                out.push_back({ 0, 0, ConesDisc * s });
                for (int k = 0; k < TriangleCount; ++k)
                {
                    float const a = 2.0f * pi * float(k) / float(TriangleCount), c = std::cos(a), n = std::sin(a);
                    for (GroundCircle const& g : ShapeCircles(GroundShape::Triangle, s))
                    {
                        float const x = TriangleOut * s - g.x;   // tip towards the middle
                        out.push_back({ x * c + g.y * n, x * n - g.y * c, g.r });
                    }
                }
                break;
            case GroundShape::DoubleCross:
            {
                float const k = 0.70710678f;
                out = ShapeCircles(GroundShape::Cross, s);
                for (size_t i = 0, n = out.size(); i < n; ++i)
                {
                    GroundCircle const g = out[i];
                    if (std::hypot(g.x, g.y) > 0.001f)
                        out.push_back({ (g.x - g.y) * k, (g.x + g.y) * k, g.r });
                }
                break;
            }
        }
        return out;
    }

    std::vector<GroundCircle> FillCircle(float r, float b)
    {
        std::vector<GroundCircle> out;
        if (b <= 0.0f)
            return out;
        out.push_back({ 0, 0, b });
        float const pi = 3.14159265f;
        float covered = b;   // the centre burst covers this far
        while (covered < r)
        {
            float const ringR = std::max(0.5f * b, std::min(covered + 0.4f * b, r - 0.5f * b));
            int const n = std::max(3, int(std::ceil(2.0f * pi * ringR / (1.2f * b))));
            for (int i = 0; i < n; ++i)
            {
                float const a = 2.0f * pi * float(i) / float(n);
                out.push_back({ std::cos(a) * ringR, std::sin(a) * ringR, b });
            }
            covered = ringR + 0.6f * b;   // safe reach of the ring (gaps between its bursts stay inside)
        }
        return out;
    }

    namespace
    {
        float const Pi = 3.14159265f;

        float Disc(float x, float y, float cx, float cy, float r) { return std::hypot(x - cx, y - cy) - r; }

        // Box with half extents hx, hy, turned by angle a around its centre.
        float Box(float x, float y, float cx, float cy, float hx, float hy, float a = 0.0f)
        {
            float const dx = x - cx, dy = y - cy;
            float const qx = std::fabs(dx * std::cos(a) + dy * std::sin(a)) - hx;
            float const qy = std::fabs(-dx * std::sin(a) + dy * std::cos(a)) - hy;
            return std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f);
        }

        float Segment(float x, float y, float ax, float ay, float bx, float by)
        {
            float const vx = bx - ax, vy = by - ay;
            float const t = std::clamp(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy), 0.0f, 1.0f);
            return std::hypot(x - ax - t * vx, y - ay - t * vy);
        }
    }

    float StarburstSize(float distance, float past, float minSize)
    {
        return std::max(minSize, (std::max(0.0f, distance) + past) / 1.15f);
    }

    // All numbers are parts of the size (size 1). Keep in step with arpg/client-patch/ground_shapes.py.
    float ShapeDistance(GroundShape shape, float s, float wx, float wy)
    {
        if (s <= 0.0f)
            return 1.0f;
        float const x = wx / s, y = wy / s;
        float d = 1e6f;
        switch (shape)
        {
            case GroundShape::Circle:
                d = Disc(x, y, 0, 0, 0.5f);
                break;
            case GroundShape::Cone:   // slice of 36 degrees, a little longer than the old circles
            {
                float const h = Pi / 10.0f;
                d = std::max(std::hypot(x, y) - 1.15f, std::fabs(y) * std::cos(h) - x * std::sin(h));
                break;
            }
            case GroundShape::Square:
                d = Box(x, y, 0, 0, 0.58f, 0.58f);
                break;
            case GroundShape::Triangle:   // pointing forward; 0.4 from the middle to each side
                for (int i = 0; i < 3; ++i)
                {
                    float const a = Pi + 2.0f * Pi * float(i) / 3.0f;
                    float const side = x * std::cos(a) + y * std::sin(a) - 0.4f;
                    d = i ? std::max(d, side) : side;
                }
                break;
            case GroundShape::Nova:
            {
                float const r = std::hypot(x, y);
                float const ring[4] = { 0.45f, 0.9f, 1.35f, 1.8f }, half[4] = { 0.07f, 0.07f, 0.1f, 0.1f };
                d = r - 0.22f;
                for (int i = 0; i < 4; ++i)
                    d = std::min(d, std::fabs(r - ring[i]) - half[i]);
                break;
            }
            case GroundShape::Checkers:
                for (int i = 0; i < Board; ++i)
                    for (int j = 0; j < Board; ++j)
                        if (Dark(i, j))
                            d = std::min(d, Box(x, y, Cell(i), Cell(j), 0.0365f, 0.0365f));
                break;
            case GroundShape::Cross:
            {
                float const c[5][2] = { { 0, 0 }, { 0.5f, 0.5f }, { 0.5f, -0.5f }, { -0.5f, 0.5f }, { -0.5f, -0.5f } };
                for (auto const& m : c)
                    for (float a : { Pi / 4.0f, -Pi / 4.0f })
                        d = std::min(d, Box(x, y, m[0], m[1], 0.4f, 0.055f, a));
                break;
            }
            case GroundShape::Spiral:
                for (int i = 1; i < LegPoints; ++i)
                {
                    float const ax = Leg[i - 1][0], ay = Leg[i - 1][1], bx = Leg[i][0], by = Leg[i][1];
                    d = std::min({ d, Segment(x, y, ax, ay, bx, by), Segment(x, y, -ay, ax, -by, bx),
                        Segment(x, y, -ax, -ay, -bx, -by), Segment(x, y, ay, -ax, by, -bx) });
                }
                d -= LegHalf;
                break;
            case GroundShape::Lane:
                d = Box(x, y, 0.515f, 0, 0.515f, 0.1f);
                break;
            case GroundShape::HalfMoon:
                d = std::max(std::hypot(x, y) - 0.56f, -x);
                break;
            case GroundShape::Meteors:
                for (int i = 0; i < Impacts; ++i)
                {
                    float cx, cy;
                    Impact(i, cx, cy);
                    d = std::min(d, Disc(x, y, cx, cy, 0.05f));
                }
                break;
            case GroundShape::Starburst:
                d = std::min(ShapeDistance(GroundShape::Cones, 1.0f, x, y), Disc(x, y, 0, 0, StarburstDisc / s));
                break;
            case GroundShape::Cones:
                d = Disc(x, y, 0, 0, ConesDisc);
                for (int k = 0; k < ConeCount; ++k)
                {
                    float const a = 2.0f * Pi * float(k) / float(ConeCount);
                    d = std::min(d, ShapeDistance(GroundShape::Cone, 1.0f, x * std::cos(a) + y * std::sin(a), -x * std::sin(a) + y * std::cos(a)));
                }
                break;
            case GroundShape::Beams:
                for (int k = -1; k <= 1; ++k)
                    d = std::min(d, Box(x, y, 0, float(k) * BeamPitch, BeamBack, 0.1f));
                break;
            case GroundShape::Grid:
                d = std::min(ShapeDistance(GroundShape::Beams, 1.0f, x, y), ShapeDistance(GroundShape::Beams, 1.0f, y, x));
                break;
            case GroundShape::Wall:
                for (int k = 0; k < WallCount; ++k)
                {
                    float const a = 2.0f * Pi * float(k) / float(WallCount);
                    d = std::min(d, Box(x, y, std::cos(a) * WallOut, std::sin(a) * WallOut, WallHalf, WallHalf, a));
                }
                break;
            case GroundShape::Triangles:
                d = Disc(x, y, 0, 0, ConesDisc);
                for (int k = 0; k < TriangleCount; ++k)
                {
                    float const a = 2.0f * Pi * float(k) / float(TriangleCount), c = std::cos(a), n = std::sin(a);
                    d = std::min(d, ShapeDistance(GroundShape::Triangle, 1.0f, TriangleOut - x * c - y * n, x * n - y * c));
                }
                break;
            case GroundShape::DoubleCross:
            {
                float const k = 0.70710678f;
                d = std::min(ShapeDistance(GroundShape::Cross, 1.0f, x, y), ShapeDistance(GroundShape::Cross, 1.0f, (x + y) * k, (y - x) * k));
                break;
            }
        }
        return d * s;
    }

    bool InsideShape(GroundShape shape, float size, float x, float y, float margin)
    {
        return ShapeDistance(shape, size, x, y) <= -margin;
    }

    float ShapeHitMargin(float size, int pct)
    {
        return std::clamp(size * 0.5f * float(100 - pct) / 100.0f, 0.0f, 0.5f);
    }

    bool WithinHeight(float shapeZ, float z, float height)
    {
        return height <= 0.0f || std::fabs(z - shapeZ) <= height;
    }

    int ShapeArtIndex(GroundShape shape, bool interruptible)
    {
        // The variants use the art of the shape they repeat.
        if (shape == GroundShape::Cones || shape == GroundShape::Starburst)
            shape = GroundShape::Cone;
        else if (shape == GroundShape::DoubleCross)
            shape = GroundShape::Cross;
        else if (shape == GroundShape::Triangles)
            shape = GroundShape::Triangle;
        else if (shape == GroundShape::Wall)
            shape = GroundShape::Square;
        else if (shape == GroundShape::Beams || shape == GroundShape::Grid)
            shape = GroundShape::Lane;
        return int(shape) + (interruptible ? 11 : 0);
    }

    int PoolArtIndex(int colour)
    {
        return 22 + std::clamp(colour, 0, 5);
    }

    std::vector<OutlinePiece> OutlinePieces(GroundShape shape, float s)
    {
        if (shape == GroundShape::DoubleCross)
            return { { GroundShape::Cross, s, 0.0f }, { GroundShape::Cross, s, Pi / 4.0f } };
        std::vector<OutlinePiece> out;
        if (shape == GroundShape::Beams || shape == GroundShape::Grid)
        {
            for (int k = -1; k <= 1; ++k)
            {
                out.push_back({ GroundShape::Lane, s, 0.0f, -BeamBack * s, float(k) * BeamPitch * s });
                if (shape == GroundShape::Grid)
                    out.push_back({ GroundShape::Lane, s, Pi / 2.0f, float(k) * BeamPitch * s, -BeamBack * s });
            }
            return out;
        }
        if (shape == GroundShape::Wall)
        {
            for (int k = 0; k < WallCount; ++k)
            {
                float const a = 2.0f * Pi * float(k) / float(WallCount);
                out.push_back({ GroundShape::Square, WallHalf / 0.58f * s, a, std::cos(a) * WallOut * s, std::sin(a) * WallOut * s });
            }
            return out;
        }
        if (shape == GroundShape::Triangles)
        {
            for (int k = 0; k < TriangleCount; ++k)
            {
                float const a = 2.0f * Pi * float(k) / float(TriangleCount);
                out.push_back({ GroundShape::Triangle, s, a + Pi, std::cos(a) * TriangleOut * s, std::sin(a) * TriangleOut * s });
            }
            out.push_back({ GroundShape::Circle, 2.0f * ConesDisc * s, 0.0f });
            return out;
        }
        if (shape != GroundShape::Cones && shape != GroundShape::Starburst)
            return { { shape, s, 0.0f } };
        for (int k = 0; k < ConeCount; ++k)
            out.push_back({ GroundShape::Cone, s, 2.0f * Pi * float(k) / float(ConeCount) });
        out.push_back({ GroundShape::Circle, 2.0f * (shape == GroundShape::Starburst ? StarburstDisc : ConesDisc * s), 0.0f });
        return out;
    }

    std::vector<FillPiece> FillPieces(GroundShape shape, float s)
    {
        std::vector<FillPiece> out;
        switch (shape)
        {
            case GroundShape::Circle:   return { { FillKind::Circle, 0, 0, s } };
            case GroundShape::Cone:     return { { FillKind::Cone, 0, 0, s } };
            case GroundShape::Square:   return { { FillKind::Square, 0, 0, s } };
            case GroundShape::Triangle: return { { FillKind::Triangle, 0, 0, s } };
            case GroundShape::Spiral:   return { { FillKind::Spiral, 0, 0, s } };
            case GroundShape::Lane:     return { { FillKind::Lane, 0, 0, s } };
            case GroundShape::HalfMoon: return { { FillKind::HalfMoon, 0, 0, s } };
            case GroundShape::Nova:     return { { FillKind::Circle, 0, 0, s * 0.44f }, { FillKind::Rings, 0, 0, s } };
            case GroundShape::Checkers:
                for (int i = 0; i < Board; ++i)
                    for (int j = 0; j < Board; ++j)
                        if (Dark(i, j))
                            out.push_back({ FillKind::Square, Cell(i) * s, Cell(j) * s, s * 0.0365f / 0.58f });
                break;
            case GroundShape::Cross:
                out.push_back({ FillKind::CrossPiece, 0, 0, s });
                for (float x : { 0.5f, -0.5f })
                    for (float y : { 0.5f, -0.5f })
                        out.push_back({ FillKind::CrossPiece, x * s, y * s, s });
                break;
            case GroundShape::Meteors:
                for (int i = 0; i < Impacts; ++i)
                {
                    float x, y;
                    Impact(i, x, y);
                    out.push_back({ FillKind::Circle, x * s, y * s, s * 0.1f });
                }
                break;
            case GroundShape::Starburst:
            case GroundShape::Cones:
                for (OutlinePiece const& o : OutlinePieces(shape, s))
                    out.push_back({ o.shape == GroundShape::Circle ? FillKind::Circle : FillKind::Cone, 0, 0, o.size, o.angle });
                break;
            case GroundShape::Beams:
            case GroundShape::Grid:
                for (OutlinePiece const& o : OutlinePieces(shape, s))
                    out.push_back({ FillKind::Lane, o.x, o.y, o.size, o.angle });
                break;
            case GroundShape::Wall:
                for (OutlinePiece const& o : OutlinePieces(shape, s))
                    out.push_back({ FillKind::Square, o.x, o.y, o.size, o.angle });
                break;
            case GroundShape::Triangles:
                for (OutlinePiece const& o : OutlinePieces(shape, s))
                    out.push_back({ o.shape == GroundShape::Circle ? FillKind::Circle : FillKind::Triangle, o.x, o.y, o.size, o.angle });
                break;
            case GroundShape::DoubleCross:
                for (float a : { 0.0f, Pi / 4.0f })
                    for (FillPiece const& p : FillPieces(GroundShape::Cross, s))
                        out.push_back({ p.kind, p.x * std::cos(a) - p.y * std::sin(a), p.x * std::sin(a) + p.y * std::cos(a), p.size, a });
                break;
        }
        return out;
    }

    float FillDistance(FillKind kind, float s, float wx, float wy)
    {
        switch (kind)
        {
            case FillKind::Circle:   return ShapeDistance(GroundShape::Circle, s, wx, wy);
            case FillKind::Cone:     return ShapeDistance(GroundShape::Cone, s, wx, wy);
            case FillKind::Square:   return ShapeDistance(GroundShape::Square, s, wx, wy);
            case FillKind::Triangle: return ShapeDistance(GroundShape::Triangle, s, wx, wy);
            case FillKind::Spiral:   return ShapeDistance(GroundShape::Spiral, s, wx, wy);
            case FillKind::Lane:     return ShapeDistance(GroundShape::Lane, s, wx, wy);
            case FillKind::HalfMoon: return ShapeDistance(GroundShape::HalfMoon, s, wx, wy);
            case FillKind::CrossPiece:
                return s * std::min(Box(wx / s, wy / s, 0, 0, 0.4f, 0.055f, Pi / 4.0f), Box(wx / s, wy / s, 0, 0, 0.4f, 0.055f, -Pi / 4.0f));
            case FillKind::Rings:
            {
                float const r = std::hypot(wx, wy) / s;
                return s * std::min({ std::fabs(r - 0.45f) - 0.07f, std::fabs(r - 0.9f) - 0.07f, std::fabs(r - 1.35f) - 0.1f,
                    std::fabs(r - 1.8f) - 0.1f });
            }
        }
        return 1e6f;
    }

    int FillArtIndex(FillKind kind, bool interruptible)
    {
        return int(kind) + (interruptible ? 9 : 0);
    }

    int PoolFillArtIndex(int colour)
    {
        return 18 + std::clamp(colour, 0, 5);
    }

    // Lists and numbering as in arpg/client-patch/ground_shapes.py (visual_table).
    int OutlineVisual(int artIndex, int pct)
    {
        if (pct <= 0 || artIndex < 0)
            return -1;
        return artIndex + 28 * (std::clamp((pct + 2) / 5, 1, 20) - 1);
    }

    int FillVisual(int fillArtIndex, int pct, uint32_t fillMs)
    {
        static int const pcts[] = { 10, 15, 20, 25, 30, 40, 50, 60 };
        static uint32_t const times[] = { 0, 1000, 1500, 2000, 2250, 2500, 2750, 3000, 3200, 3400, 3600, 3800, 4000, 4200, 4400, 4600,
            4800, 5000, 6000, 8000, 11000 };
        if (pct <= 0 || fillArtIndex < 0)
            return -1;
        int p = 0, t = 0;
        for (int i = 1; i < 8; ++i)
            if (std::abs(pcts[i] - pct) < std::abs(pcts[p] - pct))
                p = i;
        for (int i = 1; i < 21; ++i)
            if (times[i] <= fillMs)
                t = i;
        return 560 + fillArtIndex + 24 * (p + 8 * t);
    }

    bool InsideCircles(std::vector<GroundCircle> const& cs, float x, float y)
    {
        for (GroundCircle const& c : cs)
            if ((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y) <= c.r * c.r)
                return true;
        return false;
    }
}
