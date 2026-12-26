#include "Monsters/GroundArt.h"

#include "ArpgConfig.h"
#include "Core/HeightContour.h"

#include "Map.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "GridObject.h"
#include "AreaTrigger.h"   // needs GridObject.h first

#include <algorithm>
#include <cmath>
#include <functional>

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

    // Heights of the slices for one piece of a shape. No ground reached under it (over a drop, inside a wall) = at the origin's height.
    std::vector<float> PieceLayers(Arpg::Monsters::GroundFit const& fit, Arpg::M9Settings const& m, Arpg::Core::LocalBox const& box, float x,
        float y, float angle, std::function<float(float, float)> const& distance)
    {
        float lo = 0.0f, hi = 0.0f;
        if (!fit.on || !fit.field || !Arpg::Core::PieceHeights(*fit.field, box, x, y, angle, distance, lo, hi))
            return { fit.z };
        float const s = m.mechLayerSpacing;
        return Arpg::Core::LayerHeights(lo, hi, s, fit.z - (float(m.mechLayersDown) + 0.5f) * s, fit.z + (float(m.mechLayersUp) + 0.5f) * s);
    }
}

namespace Arpg::Monsters
{
    GroundFit FitShape(WorldObject const* where, Core::GroundShape shape, float size, float x, float y, float z, float angle)
    {
        GroundFit fit;
        fit.z = z;
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        if (!m.mechLayers || !where || !where->IsInWorld() || size <= 0.0f)
            return fit;
        fit.on = true;
        float const s = m.mechLayerSpacing, ca = std::cos(angle), sa = std::sin(angle);
        Core::LocalBox const box = Core::ShapeBox(shape, size);
        float const step = Core::FieldStep(box), climb = std::min(4.5f, step * 2.0f);   // up to ~63 degrees; less than a storey
        Map const* map = where->GetMap();
        uint32 const phase = where->GetPhaseMask();
        fit.field = std::make_shared<Core::HeightField const>(box, step, climb, z, z - (float(m.mechLayersDown) + 0.5f) * s,
            z + (float(m.mechLayersUp) + 0.5f) * s, [&](float lx, float ly, float from, float& g)
        {
            g = map->GetHeight(phase, x + lx * ca - ly * sa, y + lx * sa + ly * ca, from);
            return g > INVALID_HEIGHT;
        });
        bool any = false;
        for (Core::OutlinePiece const& o : Core::OutlinePieces(shape, size))
        {
            fit.outline.push_back(PieceLayers(fit, m, Core::ShapeBox(o.shape, o.size), o.x, o.y, o.angle,
                [&o](float px, float py) { return Core::ShapeDistance(o.shape, o.size, px, py); }));
            for (float lz : fit.outline.back())
            {
                fit.lo = any ? std::min(fit.lo, lz - s / 2.0f) : lz - s / 2.0f;
                fit.hi = any ? std::max(fit.hi, lz + s / 2.0f) : lz + s / 2.0f;
                any = true;
            }
        }
        return fit;
    }

    bool OnPaintedHeight(GroundFit const& fit, WorldObject const* u)
    {
        float const height = sArpgConfig.Get().m9.mechHitHeight, z = u->GetPositionZ();
        if (!fit.on)
            return Core::WithinHeight(fit.z, z, height);
        if (height <= 0.0f)
            return true;
        // The ground under the feet decides, so a jump does not help.
        float ground = u->GetMap()->GetHeight(u->GetPhaseMask(), u->GetPositionX(), u->GetPositionY(), z + 2.0f);
        if (ground <= INVALID_HEIGHT)
            ground = z;
        return z - ground <= height && ground >= fit.lo - 0.1f && ground <= fit.hi + 0.1f;
    }

    ShapeArt DrawShape(Unit* caster, Core::GroundShape shape, bool interruptible, float size, float x, float y, float z, float angle,
        int32 durationMs, uint32 fillMs, GroundFit const* given)
    {
        ShapeArt r;
        if (!caster || !caster->IsInWorld())
            return r;
        GroundFit const fit = given ? *given : FitShape(caster, shape, size, x, y, z, angle);
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        int const art = Core::ShapeArtIndex(shape, interruptible);
        std::vector<Core::OutlinePiece> const pieces = Core::OutlinePieces(shape, size);
        for (size_t i = 0; i < pieces.size(); ++i)
        {
            Core::OutlinePiece const& o = pieces[i];
            int const oa = Core::ShapeArtIndex(o.shape, interruptible);
            float const wx = x + o.x * std::cos(angle) - o.y * std::sin(angle), wy = y + o.x * std::sin(angle) + o.y * std::cos(angle);
            for (float lz : fit.on ? fit.outline[i] : std::vector<float>{ z })
                if (Draw(caster, Core::OutlineVisual(oa, m.mechShapeOutlinePct), oa, o.size, wx, wy, lz, angle + o.angle, durationMs, r.guids))
                {
                    r.outline = true;
                    ++r.layers;
                }
        }
        uint32 const grow = !m.mechShapeFill || fillMs <= m.mechShapeFillLeadMs ? 0 : fillMs - m.mechShapeFillLeadMs;
        for (Core::FillPiece const& p : Core::FillPieces(shape, size))
        {
            float const wx = x + p.x * std::cos(angle) - p.y * std::sin(angle), wy = y + p.x * std::sin(angle) + p.y * std::cos(angle);
            bool drawn = false;
            for (float lz : PieceLayers(fit, m, Core::FillBox(p.kind, p.size), p.x, p.y, p.angle,
                [&p](float px, float py) { return Core::FillDistance(p.kind, p.size, px, py); }))
                drawn |= Draw(caster, Core::FillVisual(Core::FillArtIndex(p.kind, interruptible), m.mechShapeFillPct, grow), art, p.size, wx, wy,
                    lz, angle + p.angle, durationMs, r.guids);
            r.fills += drawn;
        }
        r.contour = DrawContour(caster, shape, interruptible ? 1 : 0, art, size, x, y, z, angle, durationMs, r.guids);
        return r;
    }

    ShapeArt DrawPool(Unit* caster, int colour, float radius, float x, float y, float z, int32 durationMs, uint32 fillMs, GroundFit const* given)
    {
        ShapeArt r;
        if (!caster || !caster->IsInWorld())
            return r;
        GroundFit const fit = given ? *given : FitShape(caster, Core::GroundShape::Circle, radius * 2.0f, x, y, z, 0.0f);
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        int const art = Core::PoolArtIndex(colour);
        int const pct = fillMs ? m.lobShapeFillPct : m.lobPoolFillPct;
        for (float lz : fit.on ? fit.outline[0] : std::vector<float>{ z })   // outline and fill cover the same ground
        {
            if (Draw(caster, Core::OutlineVisual(art, m.lobShapeOutlinePct), art, radius * 2.0f, x, y, lz, 0.0f, durationMs, r.guids))
            {
                r.outline = true;
                ++r.layers;
            }
            if (Draw(caster, Core::FillVisual(Core::PoolFillArtIndex(colour), pct, m.mechShapeFill ? fillMs : 0), art, radius * 2.0f, x, y, lz,
                0.0f, durationMs, r.guids))
                r.fills = 1;
        }
        if (m.lobContour)
            r.contour = DrawContour(caster, Core::GroundShape::Circle, 2 + art - 22, art, radius * 2.0f, x, y, z, 0.0f, durationMs, r.guids);
        return r;
    }
}
