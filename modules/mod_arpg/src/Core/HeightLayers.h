// m58-terrain-layers: the client paints a ground shape only on a slice of ground about 3.3 yd high. To follow a slope the same
// piece is drawn several times, one slice above the other; the hit reaches exactly as high and as low as those slices.
#ifndef ARPG_CORE_HEIGHTLAYERS_H
#define ARPG_CORE_HEIGHTLAYERS_H

#include "GroundShapes.h"

#include <functional>
#include <vector>

namespace Arpg::Core
{
    // Around (0,0) in the shape's local frame: x from x0 to x1, y from -yh to yh.
    struct LocalBox { float x0, x1, yh; };
    LocalBox ShapeBox(GroundShape shape, float size);
    LocalBox FillBox(FillKind kind, float size);

    // Ground heights on a grid over a box, walked outwards from (0,0): a neighbour counts only when it is at most climb yd higher or
    // lower, so an upper floor, a roof or the river below a bridge is never "the ground of the shape".
    class HeightField
    {
    public:
        // ground(x, y, from, z): highest ground at a local point not above `from`; false = none. z0 = ground at (0,0). The walk
        // does not go on from ground outside lo..hi.
        HeightField(LocalBox const& box, float step, float climb, float z0, float lo, float hi,
            std::function<bool(float, float, float, float&)> const& ground);
        // Height at a local point (between the grid points); false = not reached.
        bool At(float x, float y, float& z) const;
        int Samples() const { return samples; }

    private:
        float x0, y0, step;
        int nx, ny, samples = 0;
        std::vector<float> heights;
        std::vector<char> reached;
    };

    // Grid step for a box: 1.5 yd, coarser when that were more than ~30 points a side.
    float FieldStep(LocalBox const& box);

    // The lowest and highest ground under one piece (middle at x, y, turned by angle), 0.3 yd wider on uneven
    // ground; false = no ground reached.
    bool PieceHeights(HeightField const& field, LocalBox const& box, float x, float y, float angle,
        std::function<float(float, float)> const& distance, float& lo, float& hi);

    // Heights of the slices (each `slice` yd high) that cover lo..hi, kept within minZ..maxZ; one slice when the ground is flat
    // enough. Empty when the ground is completely outside.
    std::vector<float> LayerHeights(float lo, float hi, float slice, float minZ, float maxZ);
}

#endif
