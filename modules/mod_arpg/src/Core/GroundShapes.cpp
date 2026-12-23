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
        else return false;
        return true;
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
            case GroundShape::Checkers:   // 5x5 board centred on (0,0): a circle on each dark cell, light cells stay safe
            {
                float const cell = s / 5.0f;
                for (int i = 0; i < 5; ++i)
                    for (int j = 0; j < 5; ++j)
                        if ((i + j) % 2 == 0)
                            out.push_back({ (float(i) - 2.0f) * cell, (float(j) - 2.0f) * cell, 0.6f * cell });
                break;
            }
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
            case GroundShape::Spiral:   // 3 arms; each turns ~120 degrees from the centre to the edge
            {
                float const rs = s * 0.05f, maxR = s * 0.5f;
                for (int arm = 0; arm < 3; ++arm)
                    for (float r = 2.0f * rs; r <= maxR; r += 1.5f * rs)
                    {
                        float const a = 2.0f * pi * float(arm) / 3.0f + (r / maxR) * (2.0f * pi / 3.0f);
                        out.push_back({ std::cos(a) * r, std::sin(a) * r, rs });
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
            case GroundShape::Meteors:   // 7 impacts, sunflower spread: one on the centre, the others around it
            {
                float const r = s / 8.0f, spread = s * 0.5f - r;
                for (int i = 0; i < 7; ++i)
                {
                    float const d = spread * std::sqrt(float(i) / 6.0f), a = float(i) * 2.39996f;   // golden angle
                    out.push_back({ std::cos(a) * d, std::sin(a) * d, r });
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
                for (int i = 0; i < 5; ++i)
                    for (int j = 0; j < 5; ++j)
                        if ((i + j) % 2 == 0)
                            d = std::min(d, Box(x, y, float(i - 2) * 0.2f, float(j - 2) * 0.2f, 0.095f, 0.095f));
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
                for (int arm = 0; arm < 3; ++arm)
                {
                    float px = 0.0f, py = 0.0f;
                    for (int i = 0; i <= 12; ++i)
                    {
                        float const r = 0.1f + 0.4f * float(i) / 12.0f;
                        float const a = 2.0f * Pi * float(arm) / 3.0f + r * 2.0f * (2.0f * Pi / 3.0f);
                        float const qx = std::cos(a) * r, qy = std::sin(a) * r;
                        if (i)
                            d = std::min(d, Segment(x, y, px, py, qx, qy) - 0.05f);
                        px = qx;
                        py = qy;
                    }
                }
                break;
            case GroundShape::Lane:
                d = Box(x, y, 0.515f, 0, 0.515f, 0.1f);
                break;
            case GroundShape::HalfMoon:
                d = std::max(std::hypot(x, y) - 0.56f, -x);
                break;
            case GroundShape::Meteors:
                for (int i = 0; i < 7; ++i)
                {
                    float const r = 0.375f * std::sqrt(float(i) / 6.0f), a = float(i) * 2.39996f;
                    d = std::min(d, Disc(x, y, std::cos(a) * r, std::sin(a) * r, 0.125f));
                }
                break;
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

    int ShapeArtIndex(GroundShape shape, bool interruptible)
    {
        return int(shape) + (interruptible ? 11 : 0);
    }

    int PoolArtIndex(int colour)
    {
        return 22 + std::clamp(colour, 0, 5);
    }

    bool InsideCircles(std::vector<GroundCircle> const& cs, float x, float y)
    {
        for (GroundCircle const& c : cs)
            if ((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y) <= c.r * c.r)
                return true;
        return false;
    }
}
