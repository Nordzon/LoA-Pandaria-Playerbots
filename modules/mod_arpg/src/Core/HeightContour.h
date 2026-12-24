// m45-height-contour: the line where a ground shape stops because the ground rises or drops past Arpg.Mechanic.HitHeight.
// The client fades the shape out there by itself; the line marks exactly where the hit ends.
#ifndef ARPG_CORE_HEIGHTCONTOUR_H
#define ARPG_CORE_HEIGHTCONTOUR_H

#include "GroundShapes.h"

#include <functional>
#include <vector>

namespace Arpg::Core
{
    // One straight bar with round ends in the shape's local frame: middle, direction, index in BarAspects.
    struct ContourPiece { float x, y, angle; int aspect; };

    // Bar lengths the client has, in thicknesses (arpg/client-patch/ground_shapes.py BARS).
    extern int const BarAspects[8];

    // rel(x, y) = ground height above the shape's own height at a local point. Samples about every step yd (coarser for big
    // shapes, at most ~1200 points). Sudden jumps (walls, ledges) get no line: the drawing already ends hard there.
    std::vector<ContourPiece> HeightContour(GroundShape shape, float size, float height, float thickness, float step, int maxPieces,
        std::function<float(float, float)> const& rel);

    // Client visual = visual base + this; colour 0 red, 1 orange, 2-7 Lob pools; pct in steps of 10; -1 = nothing.
    int BarVisual(int colour, int aspect, int pct);
}

#endif
