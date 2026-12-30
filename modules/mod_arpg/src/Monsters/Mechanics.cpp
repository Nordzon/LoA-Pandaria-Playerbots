#include "Monsters/Mechanics.h"

#include "ArpgConfig.h"
#include "Loot/UniqueEffects.h"
#include "ArpgHooks.h"
#include "Core/GroundShapes.h"
#include "Loot/DamageWards.h"
#include "Core/Mechanics.h"
#include "Monsters/GroundArt.h"
#include "Monsters/Moves.h"
#include "Monsters/Superuniques.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellAuras.h"

#include <map>
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "AreaTrigger.h"

#include <cmath>
#include <list>
#include <mutex>
#include <set>
#include <unordered_map>

namespace
{
    uint32 const CompanionEntry = 1000001;   // Loot/LootPet

    struct ShapeDef { std::string name; Arpg::Core::GroundShape shape; float size; uint32 castMs = 0; };   // castMs 0 = Arpg.Mechanic.CastMs
    // exact (m43): our own shape is drawn and is the hit area; else the circles are.
    struct Placed
    {
        float ox, oy, oz, angle;
        float gz = 0.0f;   // ground under the origin = the height our shape is drawn at
        std::vector<Arpg::Core::GroundCircle> circles;
        Arpg::Core::GroundShape shape = Arpg::Core::GroundShape::Circle;
        float size = 0.0f;
        bool exact = false;
        Arpg::Monsters::GroundFit fit;   // m58: the heights that are painted (exact only)
    };

    struct State
    {
        bool active = false;
        bool interruptible = false;
        bool completed = false;   // the carrier cast finished (AfterCast)
        uint32 carrier = 0;
        uint32 nextAt = 0;        // getMSTime() when the next mechanic may start
        uint32 gen = 0;           // which mechanic the scheduled checks belong to
        uint32 castMs = 0;        // this mechanic's cast (shape's cast_ms or Arpg.Mechanic.CastMs)
        bool isSmall = false;       // m18: a small skill (fast, always interruptible, % of MAX health)
        uint32 count = 0;         // m54: ground skills so far in this fight (every Arpg.Move.Every-th moves the player)
        uint32 step = 0;          // m18: where in the cycle small A, big A, small B, big B the next one is
        std::string shape;
        Placed placed;
        std::vector<ObjectGuid> markers;
        ObjectGuid target;
        std::set<ObjectGuid> wasIn;   // m52: players seen inside while it was cast (only those whose Unique rewards the dodge)
        Arpg::Core::MoveSkill move = Arpg::Core::MoveSkill::None;   // m56: Hook's lane does no damage, it yanks
        int hitPct = -1;            // m42: a dungeon boss's own hit (-1 = Arpg.Mechanic.HitPct / SmallHitPct)
        int wave = 1;               // m72: starburst has two, crossfire three
        bool keepRoot = false;      // m42: the boss stood rooted before the cast (its script): it stays so
    };

    std::mutex g_lock;
    std::vector<ShapeDef> g_shapes;                       // enabled shapes (arpg_mechanic_shape)
    std::vector<ShapeDef> g_variants;                     // m53: enabled, but not in the pick (cones / doublex / triangles replace the cone / x / triangle, see Start)
    std::vector<Arpg::Monsters::PoolSkill> g_skills;      // targeted pool (arpg_superunique_skill, stun = 0)
    std::vector<Arpg::Monsters::PoolSkill> g_stuns;       // stun pool (stun = 1)
    std::unordered_map<uint64, State> g_state;            // creature raw guid -> state

    // A copy: sArpgConfig.Get() returns the settings by value (a reference into it would dangle).
    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    // g_state's key: the guid, plus the instance (m42: two copies of a dungeon can hold the same creature guid). Open world: the guid.
    uint64 Key(Unit const* u)
    {
        return u->GetGUID().GetRawValue() ^ (uint64(u->GetInstanceId()) * 0x9E3779B97F4A7C15ull);
    }

    void Rec(Player* p, std::string const& what)
    {
        if (p)
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), what);
    }

    bool ShapeByName(std::string const& n, ShapeDef& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        for (std::vector<ShapeDef> const* list : { &g_shapes, &g_variants })
            for (ShapeDef const& d : *list)
                if (d.name == n)
                {
                    out = d;
                    return true;
                }
        return false;
    }

    // m18: [0] interruptible big, [1] solid big (the same two as before m18), [2] / [3] the small pair, all different.
    bool ShapesOf4(uint32 id, ShapeDef out[4])
    {
        std::lock_guard<std::mutex> l(g_lock);
        if (g_shapes.size() < 2)
            return false;
        uint32 idx[4];
        Arpg::Core::PickFour(id, 13, uint32(g_shapes.size()), idx);
        for (int i = 0; i < 4; ++i)
            out[i] = g_shapes[idx[i]];
        return true;
    }

    // World position of a local circle.
    void ToWorld(Placed const& pl, Arpg::Core::GroundCircle const& c, float& x, float& y)
    {
        x = pl.ox + c.x * std::cos(pl.angle) - c.y * std::sin(pl.angle);
        y = pl.oy + c.x * std::sin(pl.angle) + c.y * std::cos(pl.angle);
    }

    bool InsideWorld(Placed const& pl, std::vector<Arpg::Core::GroundCircle> const& hit, float margin, Unit const* u)
    {
        float const dx = u->GetPositionX() - pl.ox, dy = u->GetPositionY() - pl.oy;
        float const lx = dx * std::cos(pl.angle) + dy * std::sin(pl.angle);
        float const ly = -dx * std::sin(pl.angle) + dy * std::cos(pl.angle);
        if (pl.exact)   // only on ground at a height that is painted (m44, m58)
            return Arpg::Core::InsideShape(pl.shape, pl.size, lx, ly, margin) && Arpg::Monsters::OnPaintedHeight(pl.fit, u);
        return Arpg::Core::InsideCircles(hit, lx, ly);
    }

    // World position of a circle's middle on the ground; false = the shape is not painted there, so no art either.
    bool CircleSpot(Creature const* c, Placed const& pl, Arpg::Core::GroundCircle const& circle, float& wx, float& wy, float& wz)
    {
        ToWorld(pl, circle, wx, wy);
        if (pl.exact && pl.fit.on)
            return pl.fit.field && pl.fit.field->At(circle.x, circle.y, wz) && wz >= pl.fit.lo && wz <= pl.fit.hi;
        wz = c->GetMap()->GetHeight(c->GetPhaseMask(), wx, wy, pl.oz + 5.0f);
        if (wz < pl.oz - 20.0f)
            wz = pl.oz;
        return !pl.exact || Arpg::Core::WithinHeight(pl.gz, wz, M().mechHitHeight);
    }

    void SendLine(Player* p, std::string const& line)
    {
        if (p && p->GetSession() && Arpg::Scaling::IsRealPlayer(p))
            ChatHandler(p->GetSession()).SendSysMessage(line.c_str());
    }

    void RemoveMarkers(Creature* c, std::vector<ObjectGuid> const& markers)
    {
        for (ObjectGuid const& g : markers)
            if (AreaTrigger* at = ObjectAccessor::GetAreaTrigger(*c, g))
                at->Remove();
    }

    void Finish(Creature* c, uint32 gen);

    // m52 Cloak of the Near Miss: who stands in the marked area now.
    void NoteInside(Creature* c, uint32 gen)
    {
        std::list<Player*> players;
        c->GetPlayerListInGrid(players, 60.0f);
        players.remove_if([](Player* p) { return !p->IsAlive() || !Arpg::Loot::HasUniqueTrigger(p, Arpg::Core::PowerTrigger::OnDodge); });
        if (players.empty())
            return;
        int const zone = M().mechHitZonePct;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(Key(c));
        if (it == g_state.end() || !it->second.active || it->second.gen != gen)
            return;
        std::vector<Arpg::Core::GroundCircle> const hit = Arpg::Core::HitCircles(it->second.placed.circles, zone);
        float const margin = Arpg::Core::ShapeHitMargin(it->second.placed.size, zone);
        for (Player* p : players)
            if (InsideWorld(it->second.placed, hit, margin, p))
                it->second.wasIn.insert(p->GetGUID());
    }

    // m19b (owner 2026-12-04): the product of the target's "damage taken %" effects that cover physical damage (general
    // ones like Shield Wall / Barkskin / Pain Suppression and physical-only ones); 1 when Arpg.Mechanic.Reduction is off.
    float TakenMult(Unit* u, Arpg::M9Settings const& m)
    {
        if (!m.mechReductionOn || !u)
            return 1.0f;
        return u->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_SCHOOL_MASK_NORMAL) *
            Arpg::Loot::WardMult(u, true);   // m41: of the Bulwark
    }

    // before (m72): the wave this one follows. Starburst: over the gaps of that one, same spot and size, turned. Crossfire (beams,
    // beams, grid): crosswise to that one, where the player stands now.
    bool Start(Player* p, Creature* c, ShapeDef def, bool interruptible, bool isSmall, std::string& out, int hitPct = -1,
        Arpg::Core::MoveSkill move = Arpg::Core::MoveSkill::None, Placed const* before = nullptr, int wave = 1)
    {
        Arpg::M9Settings const m = M();
        // m72 (owner 2026-12-29: "it's a joke to step out of"): a Superunique's big cone is a starburst in two waves.
        if (def.shape == Arpg::Core::GroundShape::Cone && !isSmall && hitPct < 0 && m.mechStarburst)
            ShapeByName("starburst", def);
        // Its lane (not Hook's) is the crossfire: three waves that follow the player; the small one is one grid.
        if (def.shape == Arpg::Core::GroundShape::Lane && move == Arpg::Core::MoveSkill::None && hitPct < 0 && m.mechCrossfire)
            ShapeByName(isSmall ? "grid" : "beams", def);
        bool const burst = def.shape == Arpg::Core::GroundShape::Starburst;
        // m53 (owner 2026-12-26): the small cone is six cones, one aimed at the player - stand between them.
        if (def.shape == Arpg::Core::GroundShape::Cone && (m.mechSixCones >= 2 || (m.mechSixCones == 1 && isSmall)))
            ShapeByName("cones", def);
        // The cross is drawn twice, 45 degrees apart: no safe spot next to the monster.
        else if (def.shape == Arpg::Core::GroundShape::Cross && m.mechDoubleCross)
            ShapeByName("doublex", def);
        // m55 (owner 2026-12-26): the triangle is four triangles around the monster, one aimed at the player.
        else if (def.shape == Arpg::Core::GroundShape::Triangle && m.mechFourTriangles)
            ShapeByName("triangles", def);
        SpellInfo const* art = sSpellMgr->GetSpellInfo(m.mechArtSpell);
        if (isSmall)
            interruptible = true;   // m18: small skills can always be interrupted
        uint32 const carrier = interruptible ? m.mechCarrierInterrupt : m.mechCarrierSolid;
        // Faster with the player's level (5.0 s at 10 -> 3.4 s at 90); the shape's cast_ms is its base. Small: flat.
        uint32 const castMs = isSmall ? m.mechSmallCastMs : before ? (burst ? m.mechStarburstWaveMs : m.mechCrossfireWaveMs) : move == Arpg::Core::MoveSkill::Hook ? m.moveHookMs : Arpg::Core::MechanicCastMs(def.castMs ? def.castMs : m.mechCastMs,
            int(p->GetLevel()), m.mechCastBaseLevel, m.mechCastStepMs, m.mechCastStepLevels, m.mechCastMinMs);
        if (!art || !sSpellMgr->GetSpellInfo(carrier))
        {
            out = "missing art / carrier spell";
            return false;
        }
        Placed pl;
        float const angle = before ? before->angle + (burst ? Arpg::Core::StarburstTurn : float(M_PI) / 2.0f) : c->GetAngle(p);
        float size = def.size;
        if (isSmall && def.shape != Arpg::Core::GroundShape::Grid)   // (a smaller grid has no room to stand in) owner 2026-12-12: small skills at SmallSizePct % (60) of the big size - escapable in 2.5 s even slowed
            size *= float(m.mechSmallSizePct) / 100.0f;
        Arpg::Core::ShapeAnchor anchor = Arpg::Core::AnchorOf(def.shape);
        if (move == Arpg::Core::MoveSkill::Undertow)   // m54: the circle lies around the monster that pulls
        {
            anchor = Arpg::Core::ShapeAnchor::OnMob;
            size = m.movePullSize;
        }
        else if (move == Arpg::Core::MoveSkill::Trade)
            size = Arpg::Core::TradeSize(size, c->GetExactDist2d(p));
        std::string const moveName = Arpg::Core::MoveName(move);
        if (def.shape == Arpg::Core::GroundShape::Cone)
            size = Arpg::Core::ConeLengthFor(c->GetExactDist2d(p), 8.0f, 40.0f);
        else if (burst)
            size = before ? before->size : Arpg::Core::StarburstSize(c->GetExactDist2d(p), m.mechStarburstPast, size);
        else if (anchor == Arpg::Core::ShapeAnchor::MobToPlayer)
            size = std::max(size, c->GetExactDist2d(p) + 6.0f);   // lane / half-moon always reach past the player
        float const back = anchor == Arpg::Core::ShapeAnchor::MobToPlayer ? Arpg::Core::SetBack(def.shape) : 0.0f;
        size += back;   // the far end stays where it was
        WorldObject const* origin = anchor == Arpg::Core::ShapeAnchor::OnPlayer ? static_cast<WorldObject const*>(p) : c;
        pl.ox = origin->GetPositionX() - back * std::cos(angle);
        pl.oy = origin->GetPositionY() - back * std::sin(angle);
        pl.oz = origin->GetPositionZ();
        if (before && burst)
        {
            pl.ox = before->ox;
            pl.oy = before->oy;
            pl.oz = before->oz;
        }
        pl.gz = c->GetMap()->GetHeight(c->GetPhaseMask(), pl.ox, pl.oy, pl.oz + 5.0f);
        if (pl.gz < pl.oz - 20.0f)
            pl.gz = pl.oz;
        pl.angle = angle;
        pl.circles = Arpg::Core::ShapeCircles(def.shape, size);
        pl.shape = def.shape;
        pl.size = size;
        pl.exact = m.mechShapes;
        if (pl.exact)
            pl.fit = Arpg::Monsters::FitShape(c, def.shape, size, pl.ox, pl.oy, pl.gz, pl.angle);

        // State first: the cast-time hook looks it up while the carrier is prepared.
        {
            std::lock_guard<std::mutex> l(g_lock);
            State& st = g_state[Key(c)];
            if (st.active)
            {
                out = "a mechanic is already running";
                return false;
            }
            st.active = true;
            ++st.gen;
            st.interruptible = interruptible;
            st.isSmall = isSmall;
            st.completed = false;
            st.carrier = carrier;
            st.castMs = castMs;
            st.shape = def.name;
            st.placed = pl;
            st.markers.clear();
            st.wasIn.clear();
            st.target = p->GetGUID();
            st.hitPct = hitPct;
            st.move = move;
            st.wave = wave;
            st.keepRoot = hitPct >= 0 && c->HasUnitState(UNIT_STATE_ROOT);
        }
        std::vector<ObjectGuid> markers;
        float const circleScale = pl.exact ? float(m.mechShapeCirclePct) / 100.0f : 1.0f;   // m43: inside our shape's outline
        for (Arpg::Core::GroundCircle const& circle : pl.circles)
        {
            if (circleScale <= 0.0f)
                break;
            float wx, wy, wz;
            if (!CircleSpot(c, pl, circle, wx, wy, wz))
                continue;   // no art where nobody is hit
            AreaTrigger* at = new AreaTrigger;
            at->SetArpgOverrides(circle.r / 8.0f * circleScale, int32(castMs + 400));   // Earthquake art is ~8 yd at scale 1
            if (!at->CreateAreaTrigger(c->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, c, art, Position(wx, wy, wz)))
            {
                delete at;
                continue;
            }
            markers.push_back(at->GetGUID());
        }
        size_t const circlesDrawn = markers.size();
        bool shapeDrawn = false;
        int fills = 0, contour = 0, layers = 0;
        if (pl.exact)
        {
            Arpg::Monsters::ShapeArt const sa = Arpg::Monsters::DrawShape(c, def.shape, interruptible, size, pl.ox, pl.oy, pl.gz, pl.angle,
                int32(castMs + 150), castMs, &pl.fit);
            shapeDrawn = !sa.guids.empty();
            fills = sa.fills;
            contour = sa.contour;
            layers = sa.layers;
            markers.insert(markers.end(), sa.guids.begin(), sa.guids.end());
        }
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_state[Key(c)].markers = markers;
        }
        // Rooted for the cast: the carrier's interrupt flags include movement (patrol / chase broke the interruptible one).
        c->StopMoving();
        c->SetControlled(true, UNIT_STATE_ROOT);
        c->SetFacingToObject(p);
        c->CastSpell(p, carrier, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
        Spell* curSpell = c->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        bool const casting = curSpell && curSpell->GetSpellInfo()->Id == carrier;
        int32 const castTime = casting ? curSpell->GetCastTime() : -1;
        ObjectGuid const cg = c->GetGUID();
        uint32 gen = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            gen = g_state[Key(c)].gen;
        }
        NoteInside(c, gen);
        for (uint32 t = 200; t < castMs; t += 200)
            c->Schedule(Milliseconds(t), [cg, gen](Unit* u)
            {
                Creature* cc = u ? u->ToCreature() : nullptr;
                if (cc && cc->GetGUID() == cg)
                    NoteInside(cc, gen);
            });
        // Interruptible: checked every 250 ms - once the cast is gone (kick, stun, silence) the markers go at once (owner
        // 2026-11-30: "the earthquake animation continues after the cast is interrupted").
        if (interruptible)
            for (uint32 t = 250; t + 300 < castMs; t += 250)
                c->Schedule(Milliseconds(t), [cg, carrier, gen](Unit* u)
                {
                    Creature* cc = u ? u->ToCreature() : nullptr;
                    if (!cc || cc->GetGUID() != cg)
                        return;
                    Spell* cur = cc->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (!cur || cur->GetSpellInfo()->Id != carrier)
                        Finish(cc, gen);
                });
        // "Not interrupted" = still casting the carrier just before the end (a cast can also fail its last check, e.g. range,
        // without AfterCast; the player saw a full cast bar, so it goes off). AfterCast sets it too.
        c->Schedule(Milliseconds(castMs > 400 ? castMs - 300 : castMs / 2), [cg, carrier, gen](Unit* u)
        {
            Creature* cc = u ? u->ToCreature() : nullptr;
            if (!cc || cc->GetGUID() != cg)
                return;
            Spell* cur = cc->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (cur && cur->GetSpellInfo()->Id == carrier)
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_state.find(Key(cc));
                if (it != g_state.end() && it->second.active && it->second.gen == gen)
                    it->second.completed = true;
            }
        });
        c->Schedule(Milliseconds(castMs + 150), [cg, gen](Unit* u)
        {
            if (Creature* cc = u ? u->ToCreature() : nullptr)
                if (cc->GetGUID() == cg)
                    Finish(cc, gen);
        });
        std::string const name = c->GetName();
        SendLine(p, "ARPGM|start|" + std::string(interruptible ? "1" : "0") + "|" + std::to_string(castMs) + "|" +
            (wave == 2 ? def.name + "2" : move == Arpg::Core::MoveSkill::None ? def.name : moveName) + "|" + name);
        Arpg::Monsters::StartMove(p, c, move, castMs);
        out = "mechanic shape=" + def.name + " interruptible=" + (interruptible ? "1" : "0") + " circles=" +
            std::to_string(circlesDrawn) + " casting=" + (casting ? "1" : "0") + " carrier=" + std::to_string(carrier) +
            " cast_ms=" + std::to_string(castTime) + " small=" + (isSmall ? "1" : "0") + " size=" + std::to_string(int(size + 0.5f)) +
            " exact=" + (pl.exact ? "1" : "0") + " shape_drawn=" + (shapeDrawn ? "1" : "0") + " fills=" + std::to_string(fills) + " contour=" + std::to_string(contour) + " layers=" + std::to_string(layers) + " wave=" + std::to_string(wave) + " move=" + moveName;
        Rec(p, "mechanic start " + out);
        return true;
    }

    void Finish(Creature* c, uint32 gen)
    {
        State st;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_state.find(Key(c));
            if (it == g_state.end() || !it->second.active || it->second.gen != gen)
                return;
            st = it->second;
            it->second.active = false;
            it->second.nextAt = getMSTime() + urand(M().mechEveryMinMs, M().mechEveryMaxMs);   // 10-15 s
        }
        Arpg::Monsters::EndMove(c);
        Arpg::M9Settings const m = M();
        int const smallPct = st.hitPct >= 0 ? st.hitPct : m.mechSmallHitPct, bigPct = st.hitPct >= 0 ? st.hitPct : m.mechHitPct;
        Player* target = ObjectAccessor::FindPlayer(st.target);   // may have left the map (dodged by teleport)
        if (!st.keepRoot)
            c->SetControlled(false, UNIT_STATE_ROOT);
        bool const fire = c->IsAlive() && (!st.interruptible || st.completed);
        if (!fire)
        {
            RemoveMarkers(c, st.markers);
            SendLine(target, std::string("ARPGM|end|") + (c->IsAlive() ? "interrupted" : "dead") + "|0");
            Rec(target, "mechanic end shape=" + st.shape + " result=" + (c->IsAlive() ? "interrupted" : "dead"));
            return;
        }
        if (st.move == Arpg::Core::MoveSkill::Hook)   // m56: no damage; who is still in the lane is yanked in, then comes the cross
        {
            RemoveMarkers(c, st.markers);
            float const edge = Arpg::Core::ShapeHitMargin(st.placed.size, m.mechHitZonePct);
            std::vector<Arpg::Core::GroundCircle> const lane = Arpg::Core::HitCircles(st.placed.circles, m.mechHitZonePct);
            bool const caught = Arpg::Monsters::Yank(target, c, [&](Player* pl)
            {
                bool const in = InsideWorld(st.placed, lane, edge, pl);
                if (!in && st.wasIn.count(pl->GetGUID()))
                    Arpg::Loot::UniqueDodge(pl);
                return in;
            });
            SendLine(target, std::string("ARPGM|end|") + (caught ? "hooked" : "dodged") + "|0");
            Rec(target, "mechanic end shape=" + st.shape + " result=" + (caught ? "hooked" : "dodged") + " hits=0");
            ShapeDef cross;
            std::string why;
            if (caught && ShapeByName("x", cross))
                Start(target, c, cross, false, false, why);
            return;
        }
        // Explosions: a helper on every circle casts the cosmetic explosion (small circles the micro one).
        for (Arpg::Core::GroundCircle const& circle : st.placed.circles)
        {
            float wx, wy, wz;
            if (!CircleSpot(c, st.placed, circle, wx, wy, wz))
                continue;
            if (Creature* h = c->SummonCreature(WORLD_TRIGGER, wx, wy, wz, 0.0f, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(3000)))
            {
                h->SetFaction(35);
                uint32 const boom = circle.r < m.mechBoomSmallBelow ? m.mechBoomSmall : m.mechBoomBig;
                if (boom)
                    h->CastSpell(h, boom, TRIGGERED_FULL_MASK);
            }
        }
        // The hit: everyone inside the circles shrunk to HitZonePct (players and bots full, the companion half).
        std::vector<Arpg::Core::GroundCircle> const hit = Arpg::Core::HitCircles(st.placed.circles, m.mechHitZonePct);
        float const margin = Arpg::Core::ShapeHitMargin(st.placed.size, m.mechHitZonePct);
        SpellInfo const* carrierInfo = sSpellMgr->GetSpellInfo(st.carrier);
        std::list<Player*> players;
        c->GetPlayerListInGrid(players, 100.0f);
        uint32 targetDmg = 0;
        int hits = 0;
        for (Player* pl : players)
        {
            if (!pl->IsAlive())
                continue;
            if (!InsideWorld(st.placed, hit, margin, pl))
            {
                if (st.wasIn.count(pl->GetGUID()))
                    Arpg::Loot::UniqueDodge(pl);
                continue;
            }
            uint32 const base = st.isSmall ? Arpg::Core::MechanicHitMax(pl->GetMaxHealth(), smallPct, false, m.mechCompanionPct)
                                         : Arpg::Core::MechanicHit(pl->GetHealth(), bigPct, false, m.mechCompanionPct);
            float const mult = TakenMult(pl, m);
            uint32 const dmg = Arpg::Core::ReducedHit(base, mult, st.isSmall ? 0xFFFFFFFFu : (pl->GetHealth() > 1 ? pl->GetHealth() - 1 : 0));
            if (!dmg)
                continue;
            c->DealDamage(pl, dmg, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, carrierInfo, false);
            c->SendSpellNonMeleeDamageLog(pl, st.carrier, dmg, SPELL_SCHOOL_MASK_FIRE, 0, 0, false, 0);
            ++hits;
            if (pl->GetGUID() == st.target)
                targetDmg = dmg;
            Rec(pl, "mechanic hit shape=" + st.shape + " dmg=" + std::to_string(dmg) + " small=" + (st.isSmall ? "1" : "0") +
                " max=" + std::to_string(pl->GetMaxHealth()) + " base=" + std::to_string(base) + " mult=" +
                std::to_string(int(std::lround(mult * 100.0f))));
        }
        std::list<Creature*> pets;
        c->GetCreatureListWithEntryInGrid(pets, CompanionEntry, 100.0f);
        for (Creature* pet : pets)
        {
            if (!pet->IsAlive() || !InsideWorld(st.placed, hit, margin, pet))
                continue;
            uint32 const base = st.isSmall ? Arpg::Core::MechanicHitMax(pet->GetMaxHealth(), smallPct, true, m.mechCompanionPct)
                                         : Arpg::Core::MechanicHit(pet->GetHealth(), bigPct, true, m.mechCompanionPct);
            uint32 const dmg = Arpg::Core::ReducedHit(base, TakenMult(pet, m),
                st.isSmall ? 0xFFFFFFFFu : (pet->GetHealth() > 1 ? pet->GetHealth() - 1 : 0));
            if (!dmg)
                continue;
            c->DealDamage(pet, dmg, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, carrierInfo, false);
            ++hits;
            if (Player* owner = ObjectAccessor::GetPlayer(*c, pet->GetOwnerGUID()))
                Rec(owner, "mechanic companion hit shape=" + st.shape + " dmg=" + std::to_string(dmg));
            else
                Rec(target, "mechanic companion hit shape=" + st.shape + " dmg=" + std::to_string(dmg));
        }
        SendLine(target, std::string("ARPGM|end|") + (targetDmg ? "hit" : "dodged") + "|" + std::to_string(targetDmg));
        float const td = target && target->GetMap() == c->GetMap() ?
            std::hypot(target->GetPositionX() - st.placed.ox, target->GetPositionY() - st.placed.oy) : -1.0f;
        Rec(target, "mechanic end shape=" + st.shape + " result=" + (targetDmg ? "hit" : "dodged") + " hits=" + std::to_string(hits) +
            " completed=" + (st.completed ? "1" : "0") + " target_d=" + std::to_string(int(td * 10.0f) / 10.0f).substr(0, 5) +
            " players_near=" + std::to_string(players.size()));
        // m72: the second wave covers the gaps of the first, so the safe ground is what just burned.
        // Crossfire: beams, beams across, grid.
        char const* next = nullptr;
        if (st.placed.shape == Arpg::Core::GroundShape::Starburst && st.wave == 1 && m.mechStarburstWaveMs)
            next = "starburst";
        else if (st.placed.shape == Arpg::Core::GroundShape::Beams && m.mechCrossfireWaveMs)
            next = st.wave == 1 ? "beams" : "grid";
        ShapeDef def;
        if (next && c->IsAlive() && c->IsInCombat() && target && target->IsAlive() && target->GetMap() == c->GetMap() && ShapeByName(next, def))
        {
            std::string why;
            if (c->HasUnitState(UNIT_STATE_CASTING))
                c->InterruptNonMeleeSpells(false);   // its own spell would block the wave's cast
            if (!Start(target, c, def, st.interruptible, false, why, -1, Arpg::Core::MoveSkill::None, &st.placed, st.wave + 1))
                Rec(target, "mechanic wave " + std::to_string(st.wave + 1) + " not started: " + why);
        }
    }

    // m54: a movement skill with the shape that goes with it.
    bool StartMoving(Player* p, Creature* c, Arpg::Core::MoveSkill move, std::string& out)
    {
        ShapeDef def;
        char const* names[] = { "circle", "nova", "checkers", "meteors", "lane", "wall", "cones", "halfmoon" };   // = Core::MoveShape
        if (move == Arpg::Core::MoveSkill::None || !ShapeByName(names[int(move)], def))
        {
            out = "movement skill's shape is disabled";
            return false;
        }
        if (move == Arpg::Core::MoveSkill::Trade && !Arpg::Monsters::MechanicRunning(c) && Arpg::Monsters::SwapPlaces(p, c))
        {
            // The half-moon follows when the client has moved the player.
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_state[Key(c)].nextAt = getMSTime() + 3000;
            }
            c->SetControlled(true, UNIT_STATE_ROOT);
            ObjectGuid const cg = c->GetGUID(), pg = p->GetGUID();
            c->Schedule(Milliseconds(500), [cg, pg, def](Unit* u)
            {
                Creature* cc = u ? u->ToCreature() : nullptr;
                if (!cc || cc->GetGUID() != cg || Arpg::Monsters::MechanicRunning(cc))
                    return;
                Player* pp = ObjectAccessor::GetPlayer(*cc, pg);
                std::string why;
                if (!cc->IsAlive() || !pp || !pp->IsAlive() || !Start(pp, cc, def, false, false, why, -1, Arpg::Core::MoveSkill::Trade))
                    cc->SetControlled(false, UNIT_STATE_ROOT);
            });
            out = "mechanic swapped shape=" + def.name + " move=trade";
            return true;
        }
        return Start(p, c, def, Arpg::Core::MoveCanBeKicked(move), false, out, -1, move);
    }

    // m18 (owner 2026-12-04): crowd control on a Superunique is shortened - 70% / 90% / 99% for the 1st / 2nd / 3rd+ one
    // within Arpg.Superunique.CcWindowMs of the previous one (all players together), so interrupts work but nobody chains
    // it. Counts stuns, fears, roots, snares, confuses (polymorph, sap), silences and interrupt lockouts.
    struct CcTrack { uint32 lastMs = 0; uint32 count = 0; };
    std::unordered_map<uint64, CcTrack> g_cc;
    // m31: per (Superunique, player) window of crowd control on the player.
    std::map<std::pair<uint64, uint64>, Arpg::Core::PlayerCcWindow> g_ccOnPlayer;

    // The reduction for the next crowd control on this Superunique (and counts it).
    int NextCcPct(uint64 key)
    {
        Arpg::M9Settings const m = M();
        std::vector<int> const tiers = Arpg::Core::ParsePctList(m.suCcTiers.c_str());
        uint32 const now = getMSTime();
        std::lock_guard<std::mutex> l(g_lock);
        if (g_cc.size() > 500)
            g_cc.clear();
        CcTrack& t = g_cc[key];
        if (t.count && getMSTimeDiff(t.lastMs, now) > m.suCcWindowMs)
            t.count = 0;
        int const pct = Arpg::Core::CcReductionPct(t.count, tiers);
        ++t.count;
        t.lastMs = now;
        return pct;
    }

    bool IsCc(SpellInfo const* si)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (!si->Effects[i].IsAura())
                continue;
            switch (si->Effects[i].ApplyAuraName)
            {
                case SPELL_AURA_MOD_STUN: case SPELL_AURA_MOD_FEAR: case SPELL_AURA_MOD_ROOT: case SPELL_AURA_MOD_DECREASE_SPEED:
                case SPELL_AURA_MOD_CONFUSE: case SPELL_AURA_MOD_SILENCE: case SPELL_AURA_MOD_PACIFY_SILENCE:
                case SPELL_AURA_MOD_PACIFY: case SPELL_AURA_MOD_CHARM: case SPELL_AURA_TRANSFORM:
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

    class ArpgSuperuniqueCcScript : public UnitScript
    {
    public:
        ArpgSuperuniqueCcScript() : UnitScript("arpg_superunique_cc") { }

        // Diagnostic (owner 2026-12-12: "Superuniques autoattack while casting the ground spells"): with the event recorder on,
        // a melee hit from a Superunique whose ground skill is running is noted on the player, with its cast state.
        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
        {
            if (!Arpg::TestEvents::Enabled() || !target || !attacker || target->GetTypeId() != TYPEID_PLAYER ||
                attacker->GetTypeId() != TYPEID_UNIT)
                return;
            bool active = false, completed = false;
            uint32 carrier = 0;
            std::string shape;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_state.find(Key(attacker));
                if (it == g_state.end() || !it->second.active)
                    return;
                active = true;
                completed = it->second.completed;
                carrier = it->second.carrier;
                shape = it->second.shape;
            }
            Spell const* cur = attacker->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            Rec(target->ToPlayer(), "mechanic melee during skill shape=" + shape + " dmg=" + std::to_string(damage) +
                " active=" + std::to_string(active) + " completed=" + std::to_string(completed) + " casting_state=" +
                std::to_string(attacker->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0) + " current_spell=" +
                std::to_string(cur ? cur->GetSpellInfo()->Id : 0) + " carrier=" + std::to_string(carrier));
        }

        void OnAuraApply(Unit* unit, Aura* aura) override
        {
            if (unit && aura && unit->GetTypeId() == TYPEID_PLAYER)
            {
                OnPlayer(unit->ToPlayer(), aura);
                return;
            }
            if (!unit || !aura || unit->GetTypeId() != TYPEID_UNIT || aura->GetMaxDuration() <= 0 || aura->GetCasterGUID() == unit->GetGUID())
                return;
            SpellInfo const* si = aura->GetSpellInfo();
            if (si->IsPositive() || !IsCc(si) || !Arpg::Monsters::IsLiveSuperunique(unit->GetGUID().GetRawValue()))
                return;
            int const pct = NextCcPct(unit->GetGUID().GetRawValue());
            int32 const before = aura->GetMaxDuration();
            int32 const dur = Arpg::Core::CcReducedMs(before, pct, 50);
            aura->SetMaxDuration(dur);
            aura->SetDuration(dur);
            if (Unit* caster = aura->GetCaster())
                if (Player* p = caster->GetCharmerOrOwnerPlayerOrPlayerItself())
                    Rec(p, "superunique cc spell=" + std::to_string(si->Id) + " pct=" + std::to_string(pct) + " dur=" +
                        std::to_string(before) + "->" + std::to_string(dur));
        }

        static void OnPlayer(Player* p, Aura* aura);
    };

    // m31 (owner 2026-12-12): crowd control a Superunique puts on a player (new or refreshed aura). The first in a window is
    // full; every later one from the same Superunique while CcOnPlayerWindowMs is open is CcOnPlayerPct % shorter. The spell's
    // own duration is the base, so a refresh of an already shortened aura is measured from the full length.
    void ArpgSuperuniqueCcScript::OnPlayer(Player* p, Aura* aura)
    {
        Arpg::M9Settings const m = M();
        if (!m.suCcPlayerWindowMs || m.suCcPlayerPct <= 0 || aura->GetCasterGUID() == p->GetGUID())
            return;
        SpellInfo const* si = aura->GetSpellInfo();
        uint64 const su = aura->GetCasterGUID().GetRawValue();
        if (si->IsPositive() || !IsCc(si) || !Arpg::Monsters::IsLiveSuperunique(su))
            return;
        int32 const base = si->GetMaxDuration() > 0 ? si->GetMaxDuration() : aura->GetMaxDuration();
        if (base <= 0)
            return;
        int pct = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (g_ccOnPlayer.size() > 500)
                g_ccOnPlayer.clear();
            pct = Arpg::Core::PlayerCcPct(g_ccOnPlayer[{ su, p->GetGUID().GetRawValue() }], getMSTime(), m.suCcPlayerWindowMs, m.suCcPlayerPct);
        }
        int32 const dur = Arpg::Core::CcReducedMs(base, pct, 50);
        aura->SetMaxDuration(dur);
        aura->SetDuration(dur);
        Rec(p, "superunique cc on player spell=" + std::to_string(si->Id) + " pct=" + std::to_string(pct) + " dur=" +
            std::to_string(base) + "->" + std::to_string(dur));
    }

    void InterruptLockoutHook(Unit* victim, int32& durationMs)
    {
        if (!victim || victim->GetTypeId() != TYPEID_UNIT || durationMs <= 0 || !Arpg::Monsters::IsLiveSuperunique(victim->GetGUID().GetRawValue()))
            return;
        durationMs = Arpg::Core::CcReducedMs(durationMs, NextCcPct(victim->GetGUID().GetRawValue()), 50);
    }

    // Carrier spells: AfterCast = the cast finished (not interrupted).
    class spell_arpg_mechanic_carrier : public SpellScript
    {
        PrepareSpellScript(spell_arpg_mechanic_carrier);

        void HandleAfterCast()
        {
            Unit* caster = GetCaster();
            if (!caster)
                return;
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_state.find(Key(caster));
            if (it != g_state.end() && it->second.active && it->second.carrier == GetSpellInfo()->Id)
                it->second.completed = true;
        }

        void Register() override
        {
            AfterCast += SpellCastFn(spell_arpg_mechanic_carrier::HandleAfterCast);
        }
    };

    // Spell::prepare: a carrier cast by a Superunique running a mechanic lasts Arpg.Mechanic.CastMs.
    void CastTimeHook(Unit* caster, uint32 spellId, int32& castTime)
    {
        if (!caster || caster->GetTypeId() != TYPEID_UNIT)
            return;
        Arpg::M9Settings const m = M();
        if (spellId != m.mechCarrierInterrupt && spellId != m.mechCarrierSolid)
            return;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(Key(caster));
        if (it != g_state.end() && it->second.active && it->second.carrier == spellId)
            castTime = int32(it->second.castMs ? it->second.castMs : m.mechCastMs);
    }
}

namespace Arpg::Monsters
{
    std::string LoadMechanicData()
    {
        std::vector<ShapeDef> shapes, variants;
        if (QueryResult r = WorldDatabase.Query("SELECT name, size, cast_ms FROM arpg_mechanic_shape WHERE enabled = 1 ORDER BY name"))
            do
            {
                Field* f = r->Fetch();
                ShapeDef d;
                d.name = f[0].GetString();
                d.size = f[1].GetFloat();
                d.castMs = std::min<uint32>(f[2].GetUInt32(), 15000);
                // The variants stay out of the pick: one more shape would give every Superunique other skills.
                if (Arpg::Core::GroundShapeFromName(d.name, d.shape) && d.size > 0.0f)
                    (d.shape >= Arpg::Core::GroundShape::Cones ? variants : shapes).push_back(d);
            } while (r->NextRow());
        std::vector<PoolSkill> skills, stuns;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, kind, every_ms, damage_pct, min_player_level, stun FROM arpg_superunique_skill ORDER BY spell_id"))
            do
            {
                Field* f = r->Fetch();
                PoolSkill s;
                s.spell = f[0].GetUInt32();
                s.kind = f[1].GetUInt8();
                s.everyMs = f[2].GetUInt32();
                s.damagePct = f[3].GetUInt32();
                s.minLevel = f[4].GetUInt8();
                s.stun = f[5].GetUInt8() != 0;
                if (!sSpellMgr->GetSpellInfo(s.spell))
                    continue;
                (s.stun ? stuns : skills).push_back(s);
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_shapes = shapes;
        g_variants = variants;
        g_skills = skills;
        g_stuns = stuns;
        return std::to_string(shapes.size()) + " mechanic shapes, " + std::to_string(skills.size()) + " skills, " +
            std::to_string(stuns.size()) + " stuns";
    }

    void InstallMechanics()
    {
        ArpgHooks::CastTime = &CastTimeHook;
        ArpgHooks::InterruptLockout = &InterruptLockoutHook;
        RegisterSpellScript(spell_arpg_mechanic_carrier);
        new ArpgSuperuniqueCcScript();
        InstallMoves();
    }

    void MechanicTick(Player* p, Creature* c, uint32 id)
    {
        Arpg::M9Settings const m = M();
        if (!m.mechEnabled || !p || !c || !c->IsAlive())
            return;
        uint32 const now = getMSTime();
        uint64 const key = Key(c);
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (!c->IsInCombat())
            {
                auto it = g_state.find(key);
                if (it != g_state.end() && !it->second.active)
                    g_state.erase(it);
                return;
            }
            auto it = g_state.find(key);
            if (it == g_state.end())
            {
                g_state[key].nextAt = now + urand(m.mechFirstMinMs, m.mechFirstMaxMs);   // the fight just started: 4-8 s
                return;
            }
            if (it->second.active || int32(now - it->second.nextAt) < 0)
                return;
        }
        if (!p->IsAlive() || c->GetExactDist2d(p) > m.mechRange || c->HasUnitState(UNIT_STATE_CASTING) || c->HasUnitState(UNIT_STATE_STUNNED))
            return;
        ShapeDef shapes[4];
        if (!ShapesOf4(id, shapes))
            return;
        // m18 (owner 2026-12-04): the cycle small A, big A, small B, big B (3-5 s apart); without small skills the old rule:
        // which of its two big ones goes off is random each time (owner 2026-11-30).
        uint32 step = 0, count = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            step = g_state[key].step;
            count = g_state[key].count;
        }
        // m54 (owner 2026-12-26): every third ground skill also moves the player; it comes on top of the cycle.
        if (m.moveOn && int(p->GetLevel()) >= m.moveMinLevel && Arpg::Core::MoveDue(count, m.moveEvery))
        {
            std::string why;
            bool const moved = StartMoving(p, c, Arpg::Core::MoveFor(id), why);
            std::lock_guard<std::mutex> l(g_lock);
            ++g_state[key].count;   // also when it could not start: the normal ones go on
            if (!moved)
                g_state[key].nextAt = now + 1000;
            return;
        }
        bool isSmall = false;
        int which = 0;
        Arpg::Core::MechanicStep(step, m.mechSmallOn, isSmall, which);
        bool useInterruptible = true;
        ShapeDef def;
        if (isSmall)
            def = shapes[2 + which];
        else
        {
            useInterruptible = m.mechSmallOn ? which == 0 : urand(0, 1) == 0;
            def = useInterruptible ? shapes[0] : shapes[1];
        }
        std::string out;
        bool const ok = Start(p, c, def, useInterruptible, isSmall, out);
        std::lock_guard<std::mutex> l(g_lock);
        if (ok)
        {
            ++g_state[key].step;
            ++g_state[key].count;
        }
        else
            g_state[key].nextAt = now + 3000;   // try again shortly
    }

    bool ForceMechanic(Player* p, Creature* c, std::string const& shape, bool interruptible, bool isSmall, std::string& out)
    {
        ShapeDef def;
        Arpg::Core::MoveSkill const move = Arpg::Core::MoveFromName(shape);
        if (move == Arpg::Core::MoveSkill::None && !ShapeByName(shape, def))
        {
            out = "unknown or disabled shape " + shape;
            return false;
        }
        // Forced (tests / owner): the mechanic wins over a pool skill the Superunique is casting right now - the carrier
        // would be refused (casting=0, 2026-12-01: test 73 forced one mid-Smite). The natural path waits instead.
        if (c && c->HasUnitState(UNIT_STATE_CASTING))
            c->InterruptNonMeleeSpells(true);
        if (move != Arpg::Core::MoveSkill::None)
            return StartMoving(p, c, move, out);
        return Start(p, c, def, interruptible, isSmall, out);
    }

    bool BossMechanic(Player* p, Creature* c, bool quick, int hitPct, std::string& out)
    {
        ShapeDef shapes[4];
        if (!ShapesOf4(c->GetEntry(), shapes))
        {
            out = "no shapes";
            return false;
        }
        return Start(p, c, quick ? shapes[2] : shapes[1], quick, quick, out, std::max(0, hitPct));
    }

    bool MechanicRunning(Creature* c)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(Key(c));
        return it != g_state.end() && it->second.active;
    }

    void AbandonMechanic(Creature* c)
    {
        EndMove(c);
        std::lock_guard<std::mutex> l(g_lock);
        g_state.erase(Key(c));
    }

    bool MechanicDue(uint64 creatureGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(creatureGuid);
        return it != g_state.end() && !it->second.active && it->second.nextAt && int32(getMSTime() - it->second.nextAt) >= 0;
    }

    bool MechanicActive(uint64 creatureGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(creatureGuid);
        return it != g_state.end() && it->second.active;
    }

    void ForgetMechanics(uint64 creatureGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(creatureGuid);
        if (it != g_state.end() && !it->second.active)
            g_state.erase(it);
    }

    std::string DescribeMechanics(uint32 id)
    {
        ShapeDef s[4];
        if (!ShapesOf4(id, s))
            return "mechanics=none";
        return "interruptible=" + s[0].name + " solid=" + s[1].name + " small=" + s[2].name + "," + s[3].name + " move=" + Arpg::Core::MoveName(Arpg::Core::MoveFor(id));
    }

    std::vector<PoolSkill> SkillsFor(uint32 id, int playerLevel)
    {
        std::lock_guard<std::mutex> l(g_lock);
        std::vector<PoolSkill> out;
        std::vector<PoolSkill> allowed;
        for (PoolSkill const& s : g_skills)
            if (s.minLevel <= playerLevel)
                allowed.push_back(s);
        if (allowed.empty())
            return out;
        uint32 a = 0, b = 0;
        Arpg::Core::PickTwo(id, 29, uint32(allowed.size()), a, b);
        out.push_back(allowed[a]);
        if (allowed.size() > 1)
            out.push_back(allowed[b]);
        if (playerLevel >= M().mechStunLevel && !g_stuns.empty())
            out.push_back(g_stuns[(id * 7u + 3u) % g_stuns.size()]);
        return out;
    }
}
