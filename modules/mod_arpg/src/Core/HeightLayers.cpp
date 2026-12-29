#include "HeightLayers.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Arpg::Core
{
    LocalBox ShapeBox(GroundShape shape, float s)
    {
        auto round = [s](float r) { return LocalBox{ -r * s, r * s, r * s }; };
        switch (shape)
        {
            case GroundShape::Cone:        return { 0.0f, 1.18f * s, 0.42f * s };
            case GroundShape::Square:      return round(0.6f);
            case GroundShape::Triangle:    return { -0.43f * s, 0.83f * s, 0.73f * s };
            case GroundShape::Nova:        return round(1.92f);
            case GroundShape::Cross:       return round(0.87f);
            case GroundShape::DoubleCross: return round(1.22f);
            case GroundShape::Spiral:      return round(0.57f);
            case GroundShape::Lane:        return { -0.03f * s, 1.06f * s, 0.14f * s };
            case GroundShape::HalfMoon:    return { -0.03f * s, 0.6f * s, 0.6f * s };
            case GroundShape::Starburst:
            case GroundShape::Cones:       return round(1.2f);
            case GroundShape::Triangles:   return round(1.42f);
            case GroundShape::Wall:        return round(0.75f);
            case GroundShape::Meteors:     return round(0.55f);
            default:                       return round(0.52f);   // circle, checkers
        }
    }

    LocalBox FillBox(FillKind kind, float s)
    {
        switch (kind)
        {
            case FillKind::Cone:       return ShapeBox(GroundShape::Cone, s);
            case FillKind::Square:     return ShapeBox(GroundShape::Square, s);
            case FillKind::Triangle:   return ShapeBox(GroundShape::Triangle, s);
            case FillKind::Spiral:     return ShapeBox(GroundShape::Spiral, s);
            case FillKind::Lane:       return ShapeBox(GroundShape::Lane, s);
            case FillKind::HalfMoon:   return ShapeBox(GroundShape::HalfMoon, s);
            case FillKind::CrossPiece: return { -0.36f * s, 0.36f * s, 0.36f * s };
            case FillKind::Rings:      return ShapeBox(GroundShape::Nova, s);
            default:                   return ShapeBox(GroundShape::Circle, s);
        }
    }

    float FieldStep(LocalBox const& b)
    {
        return std::max({ 1.5f, (b.x1 - b.x0) / 30.0f, 2.0f * b.yh / 30.0f });
    }

    HeightField::HeightField(LocalBox const& b, float st, float climb, float z0, float lo, float hi,
        std::function<bool(float, float, float, float&)> const& ground) : step(st)
    {
        // Whole steps from (0,0), one point beyond the box on every side.
        int const left = int(std::ceil(std::max(0.0f, -b.x0) / step)) + 1, right = int(std::ceil(std::max(0.0f, b.x1) / step)) + 1;
        int const side = int(std::ceil(b.yh / step)) + 1;
        x0 = -float(left) * step;
        y0 = -float(side) * step;
        nx = left + right + 1;
        ny = 2 * side + 1;
        heights.assign(size_t(nx * ny), 0.0f);
        reached.assign(size_t(nx * ny), 0);
        std::vector<int> queue{ side * nx + left };
        heights[size_t(queue[0])] = z0;
        reached[size_t(queue[0])] = 1;
        for (size_t q = 0; q < queue.size(); ++q)
        {
            int const at = queue[q], i = at % nx, j = at / nx;
            float const z = heights[size_t(at)];
            if (z < lo || z > hi)
                continue;
            for (std::pair<int, int> const& d : { std::pair<int, int>(1, 0), { -1, 0 }, { 0, 1 }, { 0, -1 } })
            {
                int const ni = i + d.first, nj = j + d.second, n = nj * nx + ni;
                if (ni < 0 || nj < 0 || ni >= nx || nj >= ny || reached[size_t(n)])
                    continue;
                float g = 0.0f;
                ++samples;
                if (!ground(x0 + float(ni) * step, y0 + float(nj) * step, z + climb, g) || std::fabs(g - z) > climb)
                    continue;
                heights[size_t(n)] = g;
                reached[size_t(n)] = 1;
                queue.push_back(n);
            }
        }
    }

    bool HeightField::At(float x, float y, float& z) const
    {
        float const fx = (x - x0) / step, fy = (y - y0) / step;
        int const i = int(std::floor(fx)), j = int(std::floor(fy));
        if (i < 0 || j < 0 || i >= nx || j >= ny)
            return false;
        float const tx = fx - float(i), ty = fy - float(j);
        float sum = 0.0f, weight = 0.0f;
        for (int dj = 0; dj < 2; ++dj)
            for (int di = 0; di < 2; ++di)
            {
                float const w = (di ? tx : 1.0f - tx) * (dj ? ty : 1.0f - ty);
                size_t const n = size_t((j + dj) * nx + i + di);
                if (w <= 0.0f || i + di >= nx || j + dj >= ny || !reached[n])
                    continue;
                sum += w * heights[n];
                weight += w;
            }
        if (weight < 0.25f)   // mostly next to a wall or a drop
            return false;
        z = sum / weight;
        return true;
    }

    bool PieceHeights(HeightField const& field, LocalBox const& b, float x, float y, float angle,
        std::function<float(float, float)> const& distance, float& lo, float& hi)
    {
        float const ca = std::cos(angle), sa = std::sin(angle);
        // About one point per yard, 5 to 41 a side.
        auto count = [](float width) { return std::clamp(int(std::ceil(width)), 4, 40); };
        int const cx = count(b.x1 - b.x0), cy = count(2.0f * b.yh);
        bool any = false;
        for (int i = 0; i <= cx; ++i)
            for (int j = 0; j <= cy; ++j)
            {
                float const px = b.x0 + (b.x1 - b.x0) * float(i) / float(cx), py = -b.yh + 2.0f * b.yh * float(j) / float(cy);
                float z = 0.0f;
                if (distance(px, py) > 0.3f || !field.At(x + px * ca - py * sa, y + px * sa + py * ca, z))
                    continue;
                lo = any ? std::min(lo, z) : z;
                hi = any ? std::max(hi, z) : z;
                any = true;
            }
        if (any && hi - lo > 0.5f)   // uneven: a peak between two grid points
        {
            lo -= 0.3f;
            hi += 0.3f;
        }
        return any;
    }

    std::vector<float> LayerHeights(float lo, float hi, float slice, float minZ, float maxZ)
    {
        std::vector<float> out;
        if (slice <= 0.0f || hi < minZ || lo > maxZ)
            return out;
        lo = std::max(lo, minZ);
        hi = std::min(hi, maxZ);
        int const n = std::max(1, int(std::ceil((hi - lo) / slice - 0.001f)));
        float const mid = (lo + hi) / 2.0f;
        for (int k = 0; k < n; ++k)
            out.push_back(mid + (float(k) - float(n - 1) / 2.0f) * slice);
        return out;
    }
}
