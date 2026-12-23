// m43-ground-shapes: draws one of our own client markers (arpg/client-patch/ground_shapes.py) on the ground.
#ifndef ARPG_MONSTERS_GROUNDART_H
#define ARPG_MONSTERS_GROUNDART_H

#include "Define.h"
#include "ObjectGuid.h"

class Unit;

namespace Arpg::Monsters
{
    // artIndex: Core::ShapeArtIndex / PoolArtIndex. size as in Core::ShapeDistance (yd), angle = the shape's forward direction.
    // The marker belongs to caster (gone with it). Empty guid when it can't be made.
    ObjectGuid DrawShape(Unit* caster, int artIndex, float size, float x, float y, float z, float angle, int32 durationMs);
}

#endif
