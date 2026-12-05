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

    bool InsideCircles(std::vector<GroundCircle> const& cs, float x, float y)
    {
        for (GroundCircle const& c : cs)
            if ((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y) <= c.r * c.r)
                return true;
        return false;
    }
}
