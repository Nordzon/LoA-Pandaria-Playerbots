// Ground mechanic shapes drawn only with circles (change m13-superunique-mechanics, owner 2026-11-30: "Circles seem pretty
// flexible"). The hit area is exactly the union of the drawn circles, so what you see is what hits.
// Local frame: x = forward (from the origin towards the target), y = left, yards.
#ifndef ARPG_CORE_GROUNDSHAPES_H
#define ARPG_CORE_GROUNDSHAPES_H

#include <cstdint>
#include <string>
#include <vector>

namespace Arpg::Core
{
    enum class GroundShape { Circle, Cone, Square, Triangle, Nova, Checkers, Cross, Spiral, Lane, HalfMoon, Meteors, Cones, DoubleCross, Triangles, Wall, Starburst, Beams, Grid };
    struct GroundCircle { float x, y, r; };
    float constexpr StarburstDisc = 9.0f;
    // m72: size whose cones reach `past` yd beyond a target at `distance`, never below minSize. And the turn of the second
    // wave: its cones cover the gaps of the first.
    float StarburstSize(float distance, float past, float minSize);
    float constexpr StarburstTurn = 0.52359878f;   // 30 degrees

    bool GroundShapeFromName(std::string const& name, GroundShape& out);
    // size: circle / square / triangle / checkers = width, cone = length, nova = outer ring radius, cross = arm length
    // (tip to tip of the middle X). Checkers: 13x13 board, the 85 dark cells hit, the light cells are safe. Cross: five X's of small
    // circles in an X (middle + corners at +-size/2), reaching ~size. Nova: centre circle + rings at 0.45/0.9/1.35/1.8 x size.
    // Spiral: 4 legs from (0,0) out to size/2, each with a loop (safe inside).
    // DoubleCross (m53): the cross twice, the second one turned 45 degrees: eight arms, no room close to the middle.
    // Cones (m53): six cones of length size around (0,0), the first along +x, and a disc in the middle (the tips alone
    // would leave the monster's own spot safe); stand between them.
    // Triangles (m55): four triangles of size around (0,0), tips meeting there, the first one along +x, and the same disc in
    // the middle; reach 1.2 x size (corners 1.39). Stand between two of them.
    // Wall (m56): a ring of 12 blocks around (0,0), 0.37 to 0.63 x size out: safe inside and beyond.
    // Starburst (m72): the six cones with a bigger disc of fixed radius (StarburstDisc yd) in the middle: melee has to move too.
    // Beams (m72): three lanes side by side through (0,0) along x, size long, 0.2 wide, 0.13 x size of safe ground between them.
    // Grid (m72): the beams along x and along y; safe inside its four squares.
    // Lane: a band ~6 yd wide from (0,0) along +x for size. HalfMoon: the
    // half disc of radius size/2 in front (+x). Meteors: 37 circles of size/20 spread within size/2, one on (0,0).
    // Circle, square, triangle are centred on (0,0); cone starts at (0,0) and points along +x; nova rings around (0,0).
    std::vector<GroundCircle> ShapeCircles(GroundShape shape, float size);
    // Spots for fixed-size bursts (each covering burstRadius) that together cover a circle of radius r centred on (0,0):
    // the centre, then overlapping rings until r is covered. Used for the end explosion of a marker.
    std::vector<GroundCircle> FillCircle(float r, float burstRadius);
    // m43-ground-shapes: the exact outline drawn by our own client art (arpg/client-patch/ground_shapes.py has the same
    // formulas; unit test groundshapes_exact_matches_client_art keeps the two equal). Signed distance in yards to the edge
    // of the shape: negative = inside. Same local frame and size as ShapeCircles.
    float ShapeDistance(GroundShape shape, float size, float x, float y);
    // The hit area: inside the drawn outline by at least margin yards.
    bool InsideShape(GroundShape shape, float size, float x, float y, float margin);
    // Yards the hit area stays inside the outline for Arpg.Mechanic.HitZonePct (95 = 5% of half the size, at most 0.5 yd).
    float ShapeHitMargin(float size, int hitZonePct);
    // m44: at most height yd above or below the shape (0 = any height).
    bool WithinHeight(float shapeZ, float z, float height);
    // Client art: index in the visual / spell id block (22 = 11 shapes x red "move", then x orange "kick", then the 6 Lob pools).
    int ShapeArtIndex(GroundShape shape, bool interruptible);
    int PoolArtIndex(int lobColour);
    // The art of the outline: one piece, but cones = six cones + the disc in the middle, double cross = the cross twice,
    // triangles = four triangles + the disc, wall = 12 squares. Middle of the piece at (x, y), turned by angle around it.
    struct OutlinePiece { GroundShape shape; float size, angle, x = 0.0f, y = 0.0f; };
    std::vector<OutlinePiece> OutlinePieces(GroundShape shape, float size);
    // m44-shape-fill: the fill that grows inside the outline during the cast. Shapes of several parts are filled piece by piece,
    // so the safe gaps stay clear; a piece = one marker of its kind, size as ShapeDistance, middle at (x, y).
    enum class FillKind { Circle, Cone, Square, Triangle, Spiral, Lane, HalfMoon, CrossPiece, Rings };
    struct FillPiece { FillKind kind; float x, y, size, angle = 0.0f; };   // turned by angle around its own middle
    std::vector<FillPiece> FillPieces(GroundShape shape, float size);
    float FillDistance(FillKind kind, float size, float x, float y);
    int FillArtIndex(FillKind kind, bool interruptible);
    int PoolFillArtIndex(int lobColour);
    // Client visual = visual base + this; -1 = draw nothing (pct <= 0). The client has fixed steps (ground_shapes.py): outline
    // every 5 %, fill the nearest of 10 15 20 25 30 40 50 60 %, the longest fill time not above fillMs (0 / below 1 s = at once).
    int OutlineVisual(int artIndex, int pct);
    int FillVisual(int fillArtIndex, int pct, uint32_t fillMs);
    // Inside any of the circles (local coordinates).
    bool InsideCircles(std::vector<GroundCircle> const& circles, float x, float y);
}

#endif
