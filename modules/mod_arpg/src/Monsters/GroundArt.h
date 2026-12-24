// m43-ground-shapes: draws one of our own client markers (arpg/client-patch/ground_shapes.py) on the ground.
#ifndef ARPG_MONSTERS_GROUNDART_H
#define ARPG_MONSTERS_GROUNDART_H

#include "Core/GroundShapes.h"
#include "Define.h"
#include "ObjectGuid.h"

#include <vector>

class Unit;

namespace Arpg::Monsters
{
    struct ShapeArt { std::vector<ObjectGuid> guids; bool outline = false; int fills = 0; int contour = 0; };
    // Outline + fill (m44) + the line where the hit ends because of the height (m45), size as in Core::ShapeDistance (yd), angle = the shape's forward direction. fillMs = when the fill
    // reaches the outline. Strengths come from Arpg.Mechanic.Shape*. The markers belong to caster (gone with it).
    ShapeArt DrawShape(Unit* caster, Core::GroundShape shape, bool interruptible, float size, float x, float y, float z, float angle,
        int32 durationMs, uint32 fillMs);
    // A Lob pool's circle; fillMs > 0 = still flying (fill grows), 0 = the pool itself. Strengths: Arpg.Lob.*.
    ShapeArt DrawPool(Unit* caster, int lobColour, float radius, float x, float y, float z, int32 durationMs, uint32 fillMs);
}

#endif
