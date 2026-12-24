#include "Monsters/GroundArt.h"

#include "ArpgConfig.h"

#include "Map.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "GridObject.h"
#include "AreaTrigger.h"   // needs GridObject.h first

#include <cmath>

namespace
{
    // visual = Core::OutlineVisual / FillVisual (-1 = nothing), spellIndex = any of our 28 marker spells.
    bool Draw(Unit* caster, int visual, int spellIndex, float size, float x, float y, float z, float angle, int32 durationMs,
        std::vector<ObjectGuid>& out)
    {
        float const modelSize = 20.0f;   // MODEL_SIZE in ground_shapes.py
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(m.mechArtSpell);   // any real spell; the client is told our ids
        if (!caster || !caster->IsInWorld() || !si || size <= 0.0f || visual < 0)
            return false;
        AreaTrigger* at = new AreaTrigger;
        at->SetArpgOverrides(size / modelSize * m.mechShapeArtScale, durationMs);
        at->SetArpgVisual(m.mechShapeSpellBase + uint32(spellIndex), m.mechShapeVisualBase + uint32(visual));
        if (!at->CreateAreaTrigger(caster->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, caster, si, Position(x, y, z, angle)))
        {
            delete at;
            return false;
        }
        out.push_back(at->GetGUID());
        return true;
    }
}

namespace Arpg::Monsters
{
    ShapeArt DrawShape(Unit* caster, Core::GroundShape shape, bool interruptible, float size, float x, float y, float z, float angle,
        int32 durationMs, uint32 fillMs)
    {
        ShapeArt r;
        if (!caster || !caster->IsInWorld())
            return r;
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        int const art = Core::ShapeArtIndex(shape, interruptible);
        r.outline = Draw(caster, Core::OutlineVisual(art, m.mechShapeOutlinePct), art, size, x, y, z, angle, durationMs, r.guids);
        uint32 const grow = !m.mechShapeFill || fillMs <= m.mechShapeFillLeadMs ? 0 : fillMs - m.mechShapeFillLeadMs;
        for (Core::FillPiece const& p : Core::FillPieces(shape, size))
        {
            float const wx = x + p.x * std::cos(angle) - p.y * std::sin(angle), wy = y + p.x * std::sin(angle) + p.y * std::cos(angle);
            float wz = z;
            if (p.x != 0.0f || p.y != 0.0f)   // the pieces of a split shape lie on their own bit of ground
            {
                wz = caster->GetMap()->GetHeight(caster->GetPhaseMask(), wx, wy, z + 5.0f);
                if (wz < z - 20.0f)
                    wz = z;
            }
            if (Draw(caster, Core::FillVisual(Core::FillArtIndex(p.kind, interruptible), m.mechShapeFillPct, grow), art, p.size, wx, wy, wz,
                angle, durationMs, r.guids))
                ++r.fills;
        }
        return r;
    }

    ShapeArt DrawPool(Unit* caster, int colour, float radius, float x, float y, float z, int32 durationMs, uint32 fillMs)
    {
        ShapeArt r;
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        int const art = Core::PoolArtIndex(colour);
        r.outline = Draw(caster, Core::OutlineVisual(art, m.lobShapeOutlinePct), art, radius * 2.0f, x, y, z, 0.0f, durationMs, r.guids);
        int const pct = fillMs ? m.lobShapeFillPct : m.lobPoolFillPct;
        if (Draw(caster, Core::FillVisual(Core::PoolFillArtIndex(colour), pct, m.mechShapeFill ? fillMs : 0), art, radius * 2.0f, x, y, z,
            0.0f, durationMs, r.guids))
            ++r.fills;
        return r;
    }
}
