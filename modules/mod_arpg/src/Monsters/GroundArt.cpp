#include "Monsters/GroundArt.h"

#include "ArpgConfig.h"

#include "Map.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "GridObject.h"
#include "AreaTrigger.h"   // needs GridObject.h first

namespace Arpg::Monsters
{
    ObjectGuid DrawShape(Unit* caster, int artIndex, float size, float x, float y, float z, float angle, int32 durationMs)
    {
        float const modelSize = 20.0f;   // MODEL_SIZE in ground_shapes.py
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(m.mechArtSpell);   // any real spell; the client is told our ids
        if (!caster || !caster->IsInWorld() || !si || size <= 0.0f || artIndex < 0)
            return ObjectGuid::Empty;
        AreaTrigger* at = new AreaTrigger;
        at->SetArpgOverrides(size / modelSize * m.mechShapeArtScale, durationMs);
        at->SetArpgVisual(m.mechShapeSpellBase + uint32(artIndex), m.mechShapeVisualBase + uint32(artIndex));
        if (!at->CreateAreaTrigger(caster->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, caster, si, Position(x, y, z, angle)))
        {
            delete at;
            return ObjectGuid::Empty;
        }
        return at->GetGUID();
    }
}
