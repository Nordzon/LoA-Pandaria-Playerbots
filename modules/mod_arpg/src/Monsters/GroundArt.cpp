#include "Monsters/GroundArt.h"

#include "ArpgConfig.h"
#include "Core/HeightContour.h"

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
        if (!at->CreateAreaTrigger(caster->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, caster, si, Position(x, y, z + m.mechShapeLift, angle)))
        {
            delete at;
            return false;
        }
        out.push_back(at->GetGUID());
        return true;
    }

    // m45: bars along the line where the ground leaves the height slice that is hit (Arpg.Mechanic.HitHeight). Returns how many.
    int DrawContour(Unit* caster, Arpg::Core::GroundShape shape, int colour, int spellIndex, float size, float x, float y, float z,
        float angle, int32 durationMs, std::vector<ObjectGuid>& out)
    {
        float const barThickness = 0.1f;   // BAR_YD in ground_shapes.py (the bars' thickness at scale 1)
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        if (!caster || !caster->IsInWorld() || !m.mechContour || m.mechContourPct <= 0 || m.mechHitHeight <= 0.0f)
            return 0;
        Map const* map = caster->GetMap();
        uint32 const phase = caster->GetPhaseMask();
        float const ca = std::cos(angle), sa = std::sin(angle), h = m.mechHitHeight;
        auto ground = [&](float lx, float ly) -> float
        {
            float const wx = x + lx * ca - ly * sa, wy = y + lx * sa + ly * ca;
            float g = map->GetHeight(phase, wx, wy, z + h + 2.0f);
            if (g <= INVALID_HEIGHT)   // nothing below: the ground rises above the search point, or a pit
            {
                float const raw = map->GetGridHeight(wx, wy);
                g = raw > z ? raw : z - 50.0f;
            }
            return g - z;
        };
        int n = 0;
        for (Arpg::Core::ContourPiece const& p : Arpg::Core::HeightContour(shape, size, h, m.mechContourThickness, m.mechContourStep,
            m.mechContourMax, ground))
            if (Draw(caster, Arpg::Core::BarVisual(colour, p.aspect, m.mechContourPct), spellIndex, 20.0f * m.mechContourThickness / barThickness,
                x + p.x * ca - p.y * sa, y + p.x * sa + p.y * ca, z + ground(p.x, p.y), angle + p.angle, durationMs, out))
                ++n;
        return n;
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
        for (Core::OutlinePiece const& o : Core::OutlinePieces(shape, size))
        {
            int const oa = Core::ShapeArtIndex(o.shape, interruptible);
            float const wx = x + o.x * std::cos(angle) - o.y * std::sin(angle), wy = y + o.x * std::sin(angle) + o.y * std::cos(angle);
            r.outline = Draw(caster, Core::OutlineVisual(oa, m.mechShapeOutlinePct), oa, o.size, wx, wy, z, angle + o.angle, durationMs, r.guids);
        }
        uint32 const grow = !m.mechShapeFill || fillMs <= m.mechShapeFillLeadMs ? 0 : fillMs - m.mechShapeFillLeadMs;
        for (Core::FillPiece const& p : Core::FillPieces(shape, size))
        {
            float const wx = x + p.x * std::cos(angle) - p.y * std::sin(angle), wy = y + p.x * std::sin(angle) + p.y * std::cos(angle);
            if (Draw(caster, Core::FillVisual(Core::FillArtIndex(p.kind, interruptible), m.mechShapeFillPct, grow), art, p.size, wx, wy, z,
                angle + p.angle, durationMs, r.guids))
                ++r.fills;
        }
        r.contour = DrawContour(caster, shape, interruptible ? 1 : 0, art, size, x, y, z, angle, durationMs, r.guids);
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
        if (m.lobContour)
            r.contour = DrawContour(caster, Core::GroundShape::Circle, 2 + art - 22, art, radius * 2.0f, x, y, z, 0.0f, durationMs, r.guids);
        return r;
    }
}
