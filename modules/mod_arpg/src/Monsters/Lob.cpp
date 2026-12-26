#include "Monsters/Lob.h"

#include "ArpgConfig.h"
#include "Core/Lob.h"
#include "Monsters/Champions.h"
#include "Core/GroundShapes.h"
#include "Monsters/GroundArt.h"
#include "Monsters/Mechanics.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "AreaTrigger.h"
#include "Chat.h"

#include <cmath>
#include <list>
#include <mutex>
#include <set>
#include <unordered_map>
#include <vector>

namespace
{
    using Arpg::Core::LobColour;

    uint32 const CompanionEntry = 1000001;   // Loot/LootPet: the loot companion takes no part

    struct Pool { float x = 0, y = 0, z = 0, r = 0; uint32 endsAt = 0; ObjectGuid art; std::vector<ObjectGuid> shape; Arpg::Monsters::GroundFit fit; };

    struct LobState
    {
        uint32 nextAt = 0;                 // getMSTime() of the next throw (0 = not in a fight yet)
        std::vector<Pool> pools;           // pools on the ground
        std::set<ObjectGuid> affected;     // units carrying this Superunique's debuff
        uint32 debuff = 0;                 // the debuff spell those carry
        int tickPct = -1;                  // m42: a dungeon boss's own tick (-1 = Arpg.Lob.TickPct)
        ObjectGuid launcher;               // invisible thrower above the Superunique, summoned before the throw is due
    };

    std::mutex g_lock;
    std::unordered_map<uint64, LobState> g_state;   // Superunique raw guid -> state

    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    // g_state's key: the guid, plus the instance (m42: two copies of a dungeon can hold the same creature guid).
    uint64 Key(WorldObject const* where, uint64 raw)
    {
        return raw ^ (uint64(where->GetInstanceId()) * 0x9E3779B97F4A7C15ull);
    }
    uint64 Key(Creature const* c) { return Key(c, c->GetGUID().GetRawValue()); }

    void Rec(Player* p, std::string const& what)
    {
        if (p)
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), what);
    }

    // ArpgUI Mechanics.lua (hidden line): "ARPGM|lob|throw|colour|flightMs|poolMs|name", "ARPGM|lob|enter|colour",
    // "ARPGM|lob|leave|colour". Real players only.
    void SendLine(Player* p, std::string const& line)
    {
        if (p && p->GetSession() && Arpg::Scaling::IsRealPlayer(p))
            ChatHandler(p->GetSession()).SendSysMessage(line.c_str());
    }

    std::string ColourNameOfDebuff(uint32 debuff)
    {
        for (int i = 0; i < int(LobColour::Count); ++i)
            if (Arpg::Core::LobPick(M().lobDebuffs, LobColour(i)) == debuff)
                return Arpg::Core::LobColourName(LobColour(i));
        return "pool";
    }

    LobColour ColourOf(Creature* c)
    {
        return Arpg::Core::LobColourFor(c->GetName(), c->GetCreatureType(), Arpg::Monsters::BaseEntry(c->GetEntry()));
    }

    uint32 SpellDelayMs(SpellInfo const* si, float dist)
    {
        if (!si || si->Speed <= 0.0f)
            return 0;
        if (si->AttributesEx9 & SPELL_ATTR9_SPECIAL_DELAY_CALCULATION)
            return uint32(si->Speed * 1000.0f);
        return uint32(dist / si->Speed * 1000.0f);
    }

    float GroundZ(WorldObject const* o, float x, float y, float z)
    {
        float wz = o->GetMap()->GetHeight(o->GetPhaseMask(), x, y, z + 5.0f);
        return wz < z - 20.0f ? z : wz;
    }

    // Draws `art` at (x, y, z) scaled so it covers `radius` yd, for durationMs. Empty guid when the art can't be made.
    ObjectGuid DrawArt(Unit* caster, uint32 art, float artRadius, float radius, float x, float y, float z, int32 durationMs)
    {
        SpellInfo const* si = sSpellMgr->GetSpellInfo(art);
        if (!si || artRadius <= 0.0f)
            return ObjectGuid::Empty;
        AreaTrigger* at = new AreaTrigger;
        at->SetArpgOverrides(radius / artRadius, durationMs);
        if (!at->CreateAreaTrigger(caster->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, caster, si, Position(x, y, z)))
        {
            delete at;
            return ObjectGuid::Empty;
        }
        return at->GetGUID();
    }

    bool InsideAny(std::vector<Pool> const& pools, Unit const* u, uint32 now)
    {
        for (Pool const& p : pools)
            if (int32(p.endsAt - now) > 0 && Arpg::Core::InsidePool(p.x, p.y, p.r, u->GetPositionX(), u->GetPositionY()) &&
                (p.shape.empty() || Arpg::Monsters::OnPaintedHeight(p.fit, u)))   // m44, m58: as high as it is drawn
                return true;
        return false;
    }

    // Players near the pools plus their pets and guardians (not totems, not the loot companion).
    void Candidates(WorldObject const* centre, float range, std::vector<Unit*>& out)
    {
        std::list<Player*> players;
        centre->GetPlayerListInGrid(players, range);
        for (Player* p : players)
        {
            out.push_back(p);
            for (Unit* u : p->m_Controlled)
                if (u && u->IsInWorld() && u->GetTypeId() == TYPEID_UNIT && u->GetEntry() != CompanionEntry && !u->IsTotem())
                    out.push_back(u);
        }
    }

    // One enter / leave pass for every pool of this Superunique (runs on a pool's helper, every Arpg.Lob.ScanMs).
    void Scan(Unit* helper, uint64 suRaw, bool last)
    {
        Arpg::M9Settings const m = M();
        uint32 const now = getMSTime();
        Creature* c = ObjectAccessor::GetCreature(*helper, ObjectGuid(suRaw));
        bool const fighting = c && c->IsAlive() && c->IsInCombat() && !c->IsInEvadeMode();
        std::vector<Pool> pools, expired;
        std::set<ObjectGuid> affected;
        uint32 debuff = 0;
        int tickPct = m.lobTickPct;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_state.find(Key(helper, suRaw));
            if (it == g_state.end())
                return;
            for (Pool const& p : it->second.pools)
                (fighting && int32(p.endsAt - now) > 0 ? pools : expired).push_back(p);
            it->second.pools = pools;
            affected = it->second.affected;
            debuff = it->second.debuff;
            if (it->second.tickPct >= 0)
                tickPct = it->second.tickPct;
        }
        for (Pool const& p : expired)
        {
            std::vector<ObjectGuid> marks = p.shape;
            marks.push_back(p.art);
            for (ObjectGuid const& g : marks)
                if (AreaTrigger* at = g.IsEmpty() ? nullptr : ObjectAccessor::GetAreaTrigger(*helper, g))
                    at->Remove();
        }
        std::vector<Unit*> units;
        if (!pools.empty())
            Candidates(helper, m.lobPoolRadius + 40.0f, units);
        std::set<ObjectGuid> seen;
        for (Unit* u : units)
            seen.insert(u->GetGUID());
        for (ObjectGuid const& g : affected)   // also the ones that ran far away
            if (!seen.count(g))
                if (Unit* u = ObjectAccessor::GetUnit(*helper, g))
                    units.push_back(u);
        ObjectGuid const caster(suRaw);
        std::set<ObjectGuid> now_affected;
        for (Unit* u : units)
        {
            bool const inside = fighting && u->IsAlive() && u->GetMap() == helper->GetMap() && InsideAny(pools, u, now);
            bool const has = debuff && u->HasAura(debuff, caster);
            Player* owner = u->GetCharmerOrOwnerPlayerOrPlayerItself();
            bool const pet = u->GetTypeId() != TYPEID_PLAYER;
            if (inside && !has && c && debuff)
            {
                if (Aura* a = c->AddAura(debuff, u))
                {
                    uint32 const dmg = Arpg::Core::LobTick(u->GetMaxHealth(), tickPct, pet, m.lobPetPct);
                    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                        if (AuraEffect* e = a->GetEffect(i))
                            if (e->GetAuraType() == SPELL_AURA_PERIODIC_DAMAGE)
                                e->ChangeAmount(float(dmg));   // after the aura was made: fixed, no Superunique bonus
                    a->SetMaxDuration(int32(m.lobPoolMs));
                    a->SetDuration(int32(m.lobPoolMs));
                    now_affected.insert(u->GetGUID());
                    if (!pet)
                        SendLine(u->ToPlayer(), "ARPGM|lob|enter|" + ColourNameOfDebuff(debuff));
                    Rec(owner, std::string("lob enter") + (pet ? " pet" : "") + " spell=" + std::to_string(debuff) +
                        " tick=" + std::to_string(dmg));
                }
            }
            else if (!inside && has)
            {
                u->RemoveAurasDueToSpell(debuff, caster.GetRawValue());
                if (!pet)
                    SendLine(u->ToPlayer(), "ARPGM|lob|leave|" + ColourNameOfDebuff(debuff));
                Rec(owner, std::string("lob leave") + (pet ? " pet" : "") + " spell=" + std::to_string(debuff));
            }
            else if (inside && has)
                now_affected.insert(u->GetGUID());
        }
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(Key(helper, suRaw));
        if (it == g_state.end())
            return;
        it->second.affected = now_affected;
        if (!fighting && last && it->second.pools.empty())
            g_state.erase(it);
    }

    // The invisible thrower Arpg.Lob.LaunchHeight yd above the Superunique. Owner 2026-12-05: the missile showed up late -
    // a thrower made in the same moment as the throw is only known to the client at its next visibility update, which
    // drops or delays the missile. LobTick makes it Arpg.Lob.LaunchPrepareMs before the throw is due.
    TempSummon* SummonLauncher(Creature* c, Arpg::M9Settings const& m)
    {
        TempSummon* t = c->SummonCreature(WORLD_TRIGGER, c->GetPositionX(), c->GetPositionY(), c->GetPositionZ() + m.lobLaunchHeight,
            c->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, Milliseconds(m.lobLaunchPrepareMs + m.lobFlightMs + 3000));
        if (t)
        {
            t->SetFaction(35);
            t->SetDisableGravity(true);
        }
        return t;
    }

    bool Throw(Player* p, Creature* c, LobColour colour, std::string& out, int tickPct = -1)
    {
        Arpg::M9Settings const m = M();
        uint32 const missile = Arpg::Core::LobPick(m.lobMissiles, colour);
        uint32 const debuff = Arpg::Core::LobPick(m.lobDebuffs, colour);
        uint32 const art = Arpg::Core::LobPick(m.lobArt, colour);
        float const artRadius = float(Arpg::Core::LobPick(m.lobArtRadius, colour));
        if (!sSpellMgr->GetSpellInfo(missile) || !sSpellMgr->GetSpellInfo(debuff) || !sSpellMgr->GetSpellInfo(art))
        {
            out = "missing lob spell for " + std::string(Arpg::Core::LobColourName(colour)) + " (missile " +
                std::to_string(missile) + ", debuff " + std::to_string(debuff) + ", art " + std::to_string(art) + ")";
            return false;
        }
        float const x = p->GetPositionX(), y = p->GetPositionY(), z = GroundZ(p, x, y, p->GetPositionZ());
        float const dist = c->GetExactDist2d(p);
        // A normal (not triggered) instant cast: the client draws no missile for a triggered one (the go packet is either not
        // sent - our spells have no visual in the server's tables - or flagged "pending"). Owner 2026-12-05: "no missiles at all".
        // Owner 2026-12-05: in melee range the missile hardly moved or arced and hid between the models. It now starts
        // Arpg.Lob.LaunchHeight yd above the Superunique (an invisible thrower; the Superunique itself when 0 or no thrower).
        bool fromAbove = false, prepared = false;
        if (m.lobLaunchHeight > 0.0f)
        {
            ObjectGuid lg;
            {
                std::lock_guard<std::mutex> l(g_lock);
                lg = g_state[Key(c)].launcher;
                g_state[Key(c)].launcher = ObjectGuid::Empty;
            }
            Creature* t = lg.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*c, lg);
            if (t && t->IsInWorld())
            {
                prepared = true;
                // Follow the Superunique if it moved since (a short hop the client shows as movement).
                if (t->GetExactDist2d(c) > 1.0f)
                    t->NearTeleportTo(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ() + m.lobLaunchHeight, c->GetOrientation());
            }
            else
                t = SummonLauncher(c, m);
            if (t)
            {
                t->CastSpell(Position(x, y, z), missile, TRIGGERED_NONE);
                fromAbove = true;
            }
        }
        if (!fromAbove)
            c->CastSpell(Position(x, y, z), missile, TRIGGERED_NONE);
        // "X marks the spot" until the pool appears (Arpg.Lob.MarkerArt).
        bool const marked = m.lobMarkerArt && sSpellMgr->GetSpellInfo(m.lobMarkerArt) &&
            !DrawArt(c, m.lobMarkerArt, m.lobMarkerArtRadius, m.lobMarkerRadius, x, y, z, int32(m.lobFlightMs)).IsEmpty();
        // m43: the pool's full outline in its colour, already during the flight.
        // m44: filling up until it lands.
        int const shapeColour = m.mechShapes ? int(colour) : -1;
        bool const shaped = shapeColour >= 0 &&
            !Arpg::Monsters::DrawPool(c, shapeColour, m.lobPoolRadius, x, y, z, int32(m.lobFlightMs), m.lobFlightMs).guids.empty();
        uint64 const suRaw = c->GetGUID().GetRawValue();
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_state[Key(c)].debuff = debuff;
            g_state[Key(c)].tickPct = tickPct;
        }
        uint32 const flight = m.lobFlightMs;
        ObjectGuid const cg = c->GetGUID();
        c->Schedule(Milliseconds(flight), [cg, x, y, z, art, artRadius, suRaw, shapeColour](Unit* u)
        {
            Creature* cc = u ? u->ToCreature() : nullptr;
            if (!cc || cc->GetGUID() != cg || !cc->IsAlive() || !cc->IsInCombat())
                return;
            Arpg::M9Settings const m = M();
            TempSummon* h = cc->SummonCreature(WORLD_TRIGGER, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(m.lobPoolMs + 2000));
            if (!h)
                return;
            h->SetFaction(35);
            Pool pool;
            pool.x = x;
            pool.y = y;
            pool.z = z;
            pool.r = m.lobPoolRadius;
            pool.endsAt = getMSTime() + m.lobPoolMs;
            pool.art = DrawArt(cc, art, artRadius, m.lobPoolRadius, x, y, z, int32(m.lobPoolMs));
            if (shapeColour >= 0)
            {
                pool.fit = Arpg::Monsters::FitShape(cc, Arpg::Core::GroundShape::Circle, m.lobPoolRadius * 2.0f, x, y, z, 0.0f);
                pool.shape = Arpg::Monsters::DrawPool(cc, shapeColour, m.lobPoolRadius, x, y, z, int32(m.lobPoolMs), 0, &pool.fit).guids;
            }
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_state[Key(cc)].pools.push_back(pool);
            }
            for (uint32 t = 0; t < m.lobPoolMs; t += m.lobScanMs)
                h->Schedule(Milliseconds(t), [suRaw](Unit* hh) { if (hh) Scan(hh, suRaw, false); });
            h->Schedule(Milliseconds(m.lobPoolMs + 50), [suRaw](Unit* hh) { if (hh) Scan(hh, suRaw, true); });
        });
        out = "lob colour=" + std::string(Arpg::Core::LobColourName(colour)) + " missile=" + std::to_string(missile) +
            " debuff=" + std::to_string(debuff) + " art=" + std::to_string(art) + " dist=" + std::to_string(int(dist)) +
            " flight_ms=" + std::to_string(flight) + " launch=" + (fromAbove ? (prepared ? "above_ready" : "above") : "self") +
            " marker=" + (marked ? std::to_string(m.lobMarkerArt) : "0") + " shape=" + (shaped ? "1" : "0") + " spell_delay_ms=" + std::to_string(SpellDelayMs(sSpellMgr->GetSpellInfo(missile), dist));
        SendLine(p, "ARPGM|lob|throw|" + std::string(Arpg::Core::LobColourName(colour)) + "|" + std::to_string(flight) + "|" +
            std::to_string(m.lobPoolMs) + "|" + c->GetName());
        Rec(p, "lob throw " + out);
        return true;
    }
}

namespace Arpg::Monsters
{
    bool LobTick(Player* p, Creature* c)
    {
        Arpg::M9Settings const m = M();
        if (!m.lobOn || !p || !c || !c->IsAlive() || !c->IsInCombat())
            return false;
        uint32 const now = getMSTime();
        uint64 const key = Key(c);
        bool due = false, prepare = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            LobState& st = g_state[key];
            if (!st.nextAt)
            {
                st.nextAt = Arpg::Core::LobNextAt(now, m.lobEveryMinMs, m.lobEveryMaxMs, rand_norm());   // the fight just started
                return false;
            }
            due = int32(now - st.nextAt) >= 0;
            prepare = !due && m.lobLaunchHeight > 0.0f && m.lobLaunchPrepareMs && st.launcher.IsEmpty() &&
                int32(st.nextAt - now) <= int32(m.lobLaunchPrepareMs);
        }
        if (prepare)
        {
            // The thrower for the coming Lob, a moment early so the client knows it when the missile leaves.
            TempSummon* t = SummonLauncher(c, m);
            std::lock_guard<std::mutex> l(g_lock);
            g_state[key].launcher = t ? t->GetGUID() : ObjectGuid::Empty;
            return false;
        }
        if (!due)
            return false;
        // Not during a ground skill's cast (owner: the Lob goes first when both are due, it does not stack on a cast).
        if (!p->IsAlive() || MechanicRunning(c) || c->HasUnitState(UNIT_STATE_STUNNED) || c->GetExactDist2d(p) > 40.0f)
            return false;
        std::string out;
        bool const ok = Throw(p, c, ColourOf(c), out);
        std::lock_guard<std::mutex> l(g_lock);
        g_state[key].nextAt = ok ? Arpg::Core::LobNextAt(now, m.lobEveryMinMs, m.lobEveryMaxMs, rand_norm()) : now + 3000;
        return ok;
    }

    bool ForceLob(Player* p, Creature* c, std::string const& colour, std::string& out, int tickPct)
    {
        LobColour col = ColourOf(c);
        if (!colour.empty() && !Arpg::Core::LobColourFromName(colour, col))
        {
            out = "unknown colour " + colour + " (venom, embers, frost, shadow, radiance, storm)";
            return false;
        }
        if (!c->IsInCombat())
        {
            out = "the Superunique is not in combat";
            return false;
        }
        return Throw(p, c, col, out, tickPct);
    }

    void PrepareLob(Creature* c)
    {
        Arpg::M9Settings const m = M();
        if (m.lobLaunchHeight <= 0.0f || !m.lobLaunchPrepareMs)
            return;
        ObjectGuid old;
        {
            std::lock_guard<std::mutex> l(g_lock);
            old = g_state[Key(c)].launcher;
        }
        if (!old.IsEmpty() && ObjectAccessor::GetCreature(*c, old))
            return;
        TempSummon* t = SummonLauncher(c, m);
        std::lock_guard<std::mutex> l(g_lock);
        g_state[Key(c)].launcher = t ? t->GetGUID() : ObjectGuid::Empty;
    }

    bool IsLobDebuff(uint32 spell)
    {
        std::string const list = M().lobDebuffs;
        for (int i = 0; i < int(LobColour::Count); ++i)
            if (Arpg::Core::LobPick(list, LobColour(i)) == spell)
                return true;
        return false;
    }

    bool PreviewLob(Player* p, uint32 missileSpell, uint32 artSpell, float artRadius, std::string& out)
    {
        Arpg::M9Settings const m = M();
        SpellInfo const* missile = missileSpell ? sSpellMgr->GetSpellInfo(missileSpell) : nullptr;
        if (missileSpell && !missile)
        {
            out = "unknown missile spell";
            return false;
        }
        float const x = p->GetPositionX(), y = p->GetPositionY(), z = GroundZ(p, x, y, p->GetPositionZ());
        float const o = p->GetOrientation();
        float const hx = x + 15.0f * std::cos(o), hy = y + 15.0f * std::sin(o);
        TempSummon* h = p->SummonCreature(WORLD_TRIGGER, hx, hy, GroundZ(p, hx, hy, z) + 3.0f, o + float(M_PI),
            TEMPSUMMON_TIMED_DESPAWN, Milliseconds(m.lobPoolMs + 4000));
        if (!h)
        {
            out = "no helper";
            return false;
        }
        h->SetFaction(35);
        uint32 const delay = SpellDelayMs(missile, h->GetExactDist2d(x, y));
        if (missile)
            h->CastSpell(Position(x, y, z), missileSpell, TRIGGERED_NONE);   // not triggered: see Throw
        if (artSpell)
            h->Schedule(Milliseconds(delay), [artSpell, artRadius, x, y, z](Unit* u)
            {
                if (u)
                    DrawArt(u, artSpell, artRadius, M().lobPoolRadius, x, y, z, int32(M().lobPoolMs));
            });
        out = "preview missile=" + std::to_string(missileSpell) + " art=" + std::to_string(artSpell) + " art_radius=" +
            std::to_string(int(artRadius)) + " lands_ms=" + std::to_string(delay) +
            (missile && (missile->AttributesEx9 & SPELL_ATTR9_SPECIAL_DELAY_CALCULATION) ? " fixed_flight=1" : " fixed_flight=0");
        return true;
    }

    std::string DescribeLob(Player* p, Creature* c)
    {
        uint32 const now = getMSTime();
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_state.find(Key(c));
        int pools = 0;
        bool inside = false, debuff = false;
        int32 next = -1;
        if (it != g_state.end())
        {
            for (Pool const& pl : it->second.pools)
                if (int32(pl.endsAt - now) > 0)
                    ++pools;
            inside = InsideAny(it->second.pools, p, now);
            debuff = it->second.debuff && p->HasAura(it->second.debuff, c->GetGUID());
            next = it->second.nextAt ? int32(it->second.nextAt - now) : -1;
        }
        return "colour=" + std::string(Arpg::Core::LobColourName(ColourOf(c))) + " next_ms=" + std::to_string(next) +
            " pools=" + std::to_string(pools) + " inside=" + (inside ? "1" : "0") + " debuff=" + (debuff ? "1" : "0");
    }

    std::string LobColourOf(Creature* c)
    {
        return c ? Arpg::Core::LobColourName(ColourOf(c)) : "none";
    }
}
