// m43-ground-shapes: draws one of our own client markers (arpg/client-patch/ground_shapes.py) on the ground.
#ifndef ARPG_MONSTERS_GROUNDART_H
#define ARPG_MONSTERS_GROUNDART_H

#include "Core/GroundShapes.h"
#include "Core/HeightLayers.h"
#include "Define.h"
#include "ObjectGuid.h"

#include <memory>
#include <vector>

class Unit;
class WorldObject;

namespace Arpg::Monsters
{
    // m58: how a shape lies on the ground. on = drawn in slices that follow it (Arpg.Mechanic.Layers), else one slice at z.
    struct GroundFit
    {
        bool on = false;
        float z = 0.0f;                       // ground at the shape's origin
        float lo = 0.0f, hi = 0.0f;           // painted ground: lowest and highest height
        std::shared_ptr<Core::HeightField const> field;
        std::vector<std::vector<float>> outline;   // heights of the slices per Core::OutlinePieces entry
    };
    GroundFit FitShape(WorldObject const* where, Core::GroundShape shape, float size, float x, float y, float z, float angle);
    // u stands on (at most Arpg.Mechanic.HitHeight above) ground at a height that is painted. Says nothing about inside / outside.
    bool OnPaintedHeight(GroundFit const& fit, WorldObject const* u);

    // layers = slices of the outline.
    struct ShapeArt { std::vector<ObjectGuid> guids; bool outline = false; int fills = 0; int contour = 0; int layers = 0; };
    // Outline + fill (m44) + the line where the hit ends because of the height (m45), size as in Core::ShapeDistance (yd), angle = the shape's forward direction. fillMs = when the fill
    // reaches the outline. Strengths come from Arpg.Mechanic.Shape*. fit = FitShape's answer for the same place, else made here. The markers belong to caster (gone with it).
    ShapeArt DrawShape(Unit* caster, Core::GroundShape shape, bool interruptible, float size, float x, float y, float z, float angle,
        int32 durationMs, uint32 fillMs, GroundFit const* fit = nullptr);
    // A Lob pool's circle; fillMs > 0 = still flying (fill grows), 0 = the pool itself. Strengths: Arpg.Lob.*.
    ShapeArt DrawPool(Unit* caster, int lobColour, float radius, float x, float y, float z, int32 durationMs, uint32 fillMs, GroundFit const* fit = nullptr);
}

#endif
