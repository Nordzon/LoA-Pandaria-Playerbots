#include "HeightContour.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace Arpg::Core
{
    int const BarAspects[8] = { 2, 4, 8, 14, 25, 45, 70, 100 };

    namespace
    {
        struct P { float x, y; };
        using Line = std::vector<P>;

        float Dist(P const& a, P const& b) { return std::hypot(a.x - b.x, a.y - b.y); }

        float Length(Line const& l)
        {
            float s = 0.0f;
            for (size_t i = 1; i < l.size(); ++i)
                s += Dist(l[i - 1], l[i]);
            return s;
        }

        // Part of the plane a shape can reach, in sizes (EXTENT in ground_shapes.py).
        void Extent(GroundShape shape, float& x0, float& x1, float& y)
        {
            x0 = -0.52f; x1 = 0.52f; y = 0.52f;
            switch (shape)
            {
                case GroundShape::Cone:     x0 = 0.0f; x1 = 1.15f; y = 0.36f; break;
                case GroundShape::Square:   x0 = -0.58f; x1 = 0.58f; y = 0.58f; break;
                case GroundShape::Triangle: x0 = -0.4f; x1 = 0.8f; y = 0.7f; break;
                case GroundShape::Nova:     x0 = -1.9f; x1 = 1.9f; y = 1.9f; break;
                case GroundShape::Cross:    x0 = -0.83f; x1 = 0.83f; y = 0.83f; break;
                case GroundShape::Spiral:   x0 = -0.55f; x1 = 0.55f; y = 0.55f; break;
                case GroundShape::Lane:     x0 = 0.0f; x1 = 1.03f; y = 0.1f; break;
                case GroundShape::DoubleCross: x0 = -0.83f; x1 = 0.83f; y = 0.83f; break;
                case GroundShape::Starburst:
                case GroundShape::Cones:    x0 = -1.15f; x1 = 1.15f; y = 1.15f; break;
                case GroundShape::Wall:     x0 = -0.66f; x1 = 0.66f; y = 0.66f; break;
                case GroundShape::Triangles: x0 = -1.4f; x1 = 1.4f; y = 1.4f; break;
                case GroundShape::HalfMoon: x0 = 0.0f; x1 = 0.56f; y = 0.56f; break;
                default: break;
            }
        }

        // Covers the line with bars of the lengths the client has; each bar stays within tol of the line.
        void Cover(Line const& l, float t, float tol, std::vector<ContourPiece>& out)
        {
            P at = l.front();
            size_t next = 1;
            while (next < l.size())
            {
                bool placed = false;
                for (int a = 7; a >= 0 && !placed; --a)
                {
                    float const len = float(BarAspects[a]) * t;
                    size_t j = next;
                    while (j < l.size() && Dist(at, l[j]) < len)
                        ++j;
                    if (j == l.size())
                        continue;
                    // The point between l[j - 1] and l[j] that is exactly len away.
                    P lo = j == next ? at : l[j - 1], hi = l[j];
                    for (int i = 0; i < 12; ++i)
                    {
                        P const mid{ (lo.x + hi.x) / 2, (lo.y + hi.y) / 2 };
                        (Dist(at, mid) < len ? lo : hi) = mid;
                    }
                    float const ux = (hi.x - at.x) / len, uy = (hi.y - at.y) / len;
                    float off = 0.0f;
                    for (size_t i = next; i < j; ++i)
                        off = std::max(off, std::fabs((l[i].x - at.x) * uy - (l[i].y - at.y) * ux));
                    if (off > tol && a > 0)
                        continue;
                    out.push_back({ (at.x + hi.x) / 2, (at.y + hi.y) / 2, std::atan2(uy, ux), a });
                    at = hi;
                    next = j;
                    placed = true;
                }
                if (!placed)
                    break;   // less than the shortest bar left
            }
        }
    }

    std::vector<ContourPiece> HeightContour(GroundShape shape, float size, float height, float thickness, float step, int maxPieces,
        std::function<float(float, float)> const& rel)
    {
        std::vector<ContourPiece> out;
        if (size <= 0.0f || height <= 0.0f || thickness <= 0.0f || maxPieces <= 0)
            return out;
        float x0, x1, yh;
        Extent(shape, x0, x1, yh);
        x0 *= size; x1 *= size; yh *= size;
        float const s = std::max(std::max(step, 0.25f), std::sqrt((x1 - x0) * 2.0f * yh / 1100.0f));
        int const nx = int(std::ceil((x1 - x0) / s)) + 1, ny = int(std::ceil(2.0f * yh / s)) + 1;
        auto at = [&](int i, int j) { return P{ x0 + float(i) * s, -yh + float(j) * s }; };
        auto over = [&](P const& p) { return std::fabs(rel(p.x, p.y)) - height; };   // > 0 = too high or too low

        std::vector<float> f(size_t(nx * ny), 0.0f);
        std::vector<char> known(size_t(nx * ny), 0);
        auto value = [&](int i, int j)
        {
            size_t const k = size_t(i * ny + j);
            if (!known[k])
            {
                f[k] = over(at(i, j));
                known[k] = 1;
            }
            return f[k];
        };
        // Crossing on the grid edge from (i, j) along x (dir 0) or y (dir 1), found on the real ground. Key = edge.
        std::map<int, P> cross;
        std::set<int> dead;
        auto crossing = [&](int i, int j, int dir) -> int
        {
            int const key = (i * ny + j) * 2 + dir;
            if (cross.count(key))
                return key;
            if (dead.count(key))
                return -1;
            P in = at(i, j), ou = dir ? at(i, j + 1) : at(i + 1, j);
            if (value(i, j) > 0.0f)
                std::swap(in, ou);
            for (int n = 0; n < 5; ++n)
            {
                P const mid{ (in.x + ou.x) / 2, (in.y + ou.y) / 2 };
                (over(mid) > 0.0f ? ou : in) = mid;
            }
            // A slope of more than ~80 degrees = a wall or a ledge.
            if (std::fabs(rel(in.x, in.y) - rel(ou.x, ou.y)) > 0.3f + 6.0f * Dist(in, ou))
            {
                dead.insert(key);
                return -1;
            }
            cross[key] = P{ (in.x + ou.x) / 2, (in.y + ou.y) / 2 };
            return key;
        };

        std::map<int, std::vector<int>> links;
        for (int i = 0; i + 1 < nx; ++i)
            for (int j = 0; j + 1 < ny; ++j)
            {
                P const c = at(i, j);
                if (ShapeDistance(shape, size, c.x + s / 2, c.y + s / 2) > s * 0.75f)
                    continue;   // no part of the shape in this cell
                bool const a = value(i, j) > 0.0f, b = value(i + 1, j) > 0.0f, d = value(i, j + 1) > 0.0f, e = value(i + 1, j + 1) > 0.0f;
                int k[4], n = 0;
                if (a != b) k[n++] = crossing(i, j, 0);
                if (b != e) k[n++] = crossing(i + 1, j, 1);
                if (d != e) k[n++] = crossing(i, j + 1, 0);
                if (a != d) k[n++] = crossing(i, j, 1);
                for (int q = 0; q + 1 < n; q += 2)
                    if (k[q] >= 0 && k[q + 1] >= 0)
                    {
                        links[k[q]].push_back(k[q + 1]);
                        links[k[q + 1]].push_back(k[q]);
                    }
            }

        // Chains of crossings: open ones from their ends first, then the closed loops.
        std::vector<Line> lines;
        std::set<int> used;
        auto walk = [&](int from)
        {
            Line l;
            int cur = from;
            while (cur >= 0)
            {
                used.insert(cur);
                l.push_back(cross[cur]);
                int nxt = -1;
                for (int o : links[cur])
                    if (!used.count(o))
                        nxt = o;
                if (nxt < 0 && l.size() > 2)
                    for (int o : links[cur])
                        if (o == from)
                            l.push_back(cross[from]);   // closed
                cur = nxt;
            }
            // Only the part inside the shape, in small steps.
            Line run;
            auto flush = [&]
            {
                if (run.size() > 1 && Length(run) >= std::max(1.0f, 2.0f * thickness))
                    lines.push_back(run);
                run.clear();
            };
            for (size_t i = 1; i < l.size(); ++i)
            {
                int const parts = std::max(1, int(std::ceil(Dist(l[i - 1], l[i]) / 0.25f)));
                for (int q = i == 1 ? 0 : 1; q <= parts; ++q)
                {
                    float const u = float(q) / float(parts);
                    P const p{ l[i - 1].x + (l[i].x - l[i - 1].x) * u, l[i - 1].y + (l[i].y - l[i - 1].y) * u };
                    if (ShapeDistance(shape, size, p.x, p.y) <= 0.0f)
                        run.push_back(p);
                    else
                        flush();
                }
            }
            flush();
        };
        for (auto const& kv : links)
            if (kv.second.size() == 1 && !used.count(kv.first))
                walk(kv.first);
        for (auto const& kv : links)
            if (!used.count(kv.first))
                walk(kv.first);

        // Longest lines first; too many bars -> rougher (longer) bars, in the end the shortest lines are dropped.
        std::stable_sort(lines.begin(), lines.end(), [](Line const& a, Line const& b) { return Length(a) > Length(b); });
        float tol = std::max(0.2f, thickness * 0.5f);
        for (int tries = 0; tries < 6; ++tries, tol *= 1.6f)
        {
            out.clear();
            for (Line const& l : lines)
                Cover(l, thickness, tol, out);
            if (int(out.size()) <= maxPieces)
                return out;
        }
        out.resize(size_t(maxPieces));
        return out;
    }

    int BarVisual(int colour, int aspect, int pct)
    {
        if (pct <= 0 || aspect < 0 || aspect > 7)
            return -1;
        return 4592 + std::clamp(colour, 0, 7) + 8 * (aspect + 8 * (std::clamp((pct + 5) / 10, 1, 10) - 1));
    }
}
