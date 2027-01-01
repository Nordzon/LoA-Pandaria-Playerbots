#include "Dungeons/Gauntlet.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Character/LevelNodes.h"
#include "Core/Gauntlet.h"
#include "Dungeons/InstanceScaling.h"
#include "Monsters/Superuniques.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <vector>

namespace
{
    uint32 const GauntletMap = 389;                                       // Ragefire Chasm
    Position const Entrance = { 0.8f, -8.2f, -15.5f, 4.71f };
    Position const DoorOutside = { 1813.15f, -4415.75f, -18.29f, 2.0f };  // Orgrimmar, where the dungeon's own exit leads

    // One run. Changed only by the thread of its own map; the atomics are read by menus and commands elsewhere.
    struct Run
    {
        uint32 owner = 0;
        uint32 instance = 0;
        int level = 0;
        std::vector<uint32> opponents;            // superunique ids
        std::atomic<int> step{ 0 };               // beaten so far
        std::atomic<uint64> creature{ 0 };
        std::atomic<uint64> finale{ 0 };
        std::atomic<bool> done{ false };
        std::atomic<uint32> lastInsideMs{ 0 };
        uint32 startMs = 0;
        uint32 nextAtMs = 0;
        uint32 fightMs = 0;                       // last time the opponent fought a living player
        uint32 reviveMs = 0;                      // last revive at the entrance
        int deaths = 0;
        int nodes = 0;
        bool greeted = false;
        std::unordered_map<uint32, double> gotPct;   // character -> XP from the kills in % of its level
    };
    using RunPtr = std::shared_ptr<Run>;

    struct Home
    {
        bool active = false;                      // inside, `pos` is where it came from
        uint32 map = 0;
        Position pos;
        uint32 runs = 0, bestS = 0;
        bool sendHome = false;
        uint32 deadSinceMs = 0;
        uint32 lastTickMs = 0;
        uint32 visited = 0;                       // instance of its last run
    };

    std::mutex g_lock;
    std::vector<Position> g_spots;
    std::unordered_map<uint32, RunPtr> g_runs;    // instance id -> run
    std::unordered_map<uint32, uint32> g_pending; // character -> getMSTime of its "enter"
    std::unordered_map<uint32, Home> g_home;      // character

    uint32 Low(Player* p) { return p->GetGUID().GetCounter(); }

    void Rec(Player* p, std::string const& line)
    {
        if (p && Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(Low(p), line);
    }

    std::vector<Player*> Inside(Map* map)
    {
        std::vector<Player*> out;
        for (auto const& ref : map->GetPlayers())
            if (Player* p = ref.GetSource())
                if (p->IsInWorld() && Arpg::Scaling::IsRealPlayer(p))
                    out.push_back(p);
        return out;
    }

    void Say(Player* p, std::string const& text, bool big = false)
    {
        if (!p || !p->GetSession())
            return;
        ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000%s|r", text.c_str());
        if (big)
            p->GetSession()->SendNotification("%s", text.c_str());
    }

    std::string Clock(uint32 s)
    {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%u:%02u", s / 60, s % 60);
        return buf;
    }

    std::vector<Position> Spots()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_spots;
    }

    bool Expired(Run const& r, uint32 now)
    {
        return getMSTimeDiff(r.lastInsideMs, now) > sArpgConfig.Get().m9.gauntletResumeMin * MINUTE * IN_MILLISECONDS;
    }

    RunPtr FindRun(uint32 instance)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto const it = g_runs.find(instance);
        return it == g_runs.end() ? nullptr : it->second;
    }

    RunPtr RunHere(Player* p)
    {
        return p->GetMapId() == GauntletMap ? FindRun(p->GetInstanceId()) : nullptr;
    }

    void EndRun(uint32 instance)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (!g_runs.erase(instance))
                return;
        }
        Arpg::Monsters::ForgetInstance(instance);
    }

    // The unfinished run this character belongs to: its own, else one of its group.
    RunPtr OpenRun(Player* p)
    {
        uint32 const now = getMSTime(), low = Low(p);
        std::vector<RunPtr> all;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& kv : g_runs)
                all.push_back(kv.second);
        }
        RunPtr mates;
        for (RunPtr const& r : all)
        {
            if (r->done || Expired(*r, now))
                continue;
            if (r->owner == low)
                return r;
            if (p->GetGroup() && p->GetGroup()->IsMember(ObjectGuid::Create<HighGuid::Player>(r->owner)))
                mates = r;
        }
        return mates;
    }

    // A character that asked to enter has arrived on this map (called while its first creatures load, before it is in the world).
    bool StartPending(Map* map)
    {
        Player* owner = nullptr;
        for (auto const& ref : map->GetPlayers())
            if (Player* p = ref.GetSource())
            {
                std::lock_guard<std::mutex> l(g_lock);
                if (g_pending.erase(Low(p)))
                {
                    owner = p;
                    break;
                }
            }
        if (!owner)
            return false;
        RunPtr r = std::make_shared<Run>();
        r->owner = Low(owner);
        r->instance = map->GetInstanceId();
        r->level = owner->GetLevel();
        r->opponents = Arpg::Monsters::GauntletLineUp(r->level, int(Spots().size()), {});
        r->startMs = r->lastInsideMs = getMSTime();
        r->nextAtMs = r->startMs + sArpgConfig.Get().m9.gauntletPauseS * IN_MILLISECONDS;
        Arpg::Monsters::ForgetInstance(r->instance);   // instance ids are used again
        std::lock_guard<std::mutex> l(g_lock);
        g_runs[r->instance] = r;
        return true;
    }

    void SaveHome(uint32 low, Home const& h)
    {
        CharacterDatabase.PExecute("REPLACE INTO character_arpg_gauntlet (guid, active, map, x, y, z, o, runs, best_s) VALUES "
            "(%u, %u, %u, %f, %f, %f, %f, %u, %u)", low, h.active ? 1u : 0u, h.map, h.pos.GetPositionX(), h.pos.GetPositionY(),
            h.pos.GetPositionZ(), h.pos.GetOrientation(), h.runs, h.bestS);
    }

    Home HomeOf(uint32 low)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_home[low];
    }

    void GoHome(Player* p)
    {
        Home const h = HomeOf(Low(p));
        if (!h.active || !p->TeleportTo(h.map, h.pos.GetPositionX(), h.pos.GetPositionY(), h.pos.GetPositionZ(), h.pos.GetOrientation()))
            p->TeleportTo(p->m_homebindMapId, p->m_homebindX, p->m_homebindY, p->m_homebindZ, p->GetOrientation());
    }

    // Level ground around `c` that can be seen from it, for a node.
    bool NodeSpot(Creature* c, Position& pos)
    {
        Map* map = c->GetMap();
        Position const home = c->GetHomePosition();
        for (int i = 0; i < 40; ++i)
        {
            float const a = frand(0.0f, 2.0f * float(M_PI)), d = frand(5.0f, 16.0f);
            float const x = home.GetPositionX() + d * std::cos(a), y = home.GetPositionY() + d * std::sin(a);
            float const z = map->GetHeight(c->GetPhaseMask(), x, y, home.GetPositionZ() + 3.0f);
            if (z <= INVALID_HEIGHT || std::fabs(z - home.GetPositionZ()) > 3.0f || map->IsInWater(c->GetPhaseMask(), x, y, z + 0.3f) ||
                !map->isInLineOfSight(home.GetPositionX(), home.GetPositionY(), home.GetPositionZ() + 2.0f, x, y, z + 1.0f, c->GetPhaseMask(), VMAP::ModelIgnoreFlags::Nothing))
                continue;
            pos.Relocate(x, y, z, a);
            return true;
        }
        return false;
    }

    void DropNodes(Run& r, Creature* c, int step)
    {
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        int level = 1;
        std::vector<Player*> const players = Inside(c->GetMap());
        for (Player* p : players)
            level = std::max(level, int(p->GetLevel()));   // as m63: the highest level near decides
        int const n = Arpg::Core::GauntletNodes(m.gauntletNodes, int(r.opponents.size()), step);
        for (int i = 0; i < n; ++i)
        {
            uint32 const entry = Arpg::Character::NodeForLevel(int(urand(1, 2)), level, rand32());
            Position pos;
            if (!entry || !NodeSpot(c, pos))
                continue;
            float const o = pos.GetOrientation();
            GameObject* go = c->SummonGameObject(entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), o,
                G3D::Quat(0.0f, 0.0f, std::sin(o / 2.0f), std::cos(o / 2.0f)), 2 * HOUR, GO_SUMMON_TIMED_DESPAWN);
            if (!go)
                continue;
            ++r.nodes;
            for (Player* p : players)
                Rec(p, "gauntlet node step=" + std::to_string(step + 1) + " entry=" + std::to_string(entry) + " name=" + go->GetName() +
                    " dist=" + std::to_string(int(c->GetExactDist2d(go))));
        }
    }

    void Finish(Run& r, Map* map)
    {
        r.done = true;
        uint32 const took = getMSTimeDiff(r.startMs, getMSTime()) / IN_MILLISECONDS;
        float const minPct = sArpgConfig.Get().m9.gauntletXpMinPct;
        for (Player* p : Inside(map))
        {
            uint32 const low = Low(p);
            uint32 bonus = 0;
            double const got = r.gotPct.count(low) ? r.gotPct[low] : 0.0;
            if (p->GetLevel() < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
                if ((bonus = Arpg::Core::GauntletFinishXp(got, p->GetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP), minPct)) != 0)
                    p->GiveXP(bonus, nullptr);
            Home h;
            {
                std::lock_guard<std::mutex> l(g_lock);
                Home& hh = g_home[low];
                ++hh.runs;
                if (!hh.bestS || took < hh.bestS)
                    hh.bestS = took;
                h = hh;
            }
            SaveHome(low, h);
            Say(p, "You have beaten the Gauntlet! All " + std::to_string(r.opponents.size()) + " opponents in " + Clock(took) + " (your best: " +
                Clock(h.bestS) + ").", true);
            if (bonus)
                Say(p, "Finishing bonus: " + std::to_string(bonus) + " experience.");
            Say(p, "Loot and gather in peace, then right-click your companion (or type .gauntlet leave) to go back to where you were.");
            char buf[160];
            std::snprintf(buf, sizeof(buf), "gauntlet finish opponents=%u seconds=%u deaths=%d got_pct=%.2f bonus=%u nodes=%d runs=%u",
                uint32(r.opponents.size()), took, r.deaths, got, bonus, r.nodes, h.runs);
            Rec(p, buf);
        }
    }

    void Beaten(Run& r, Creature* c)
    {
        r.creature = 0;
        int const step = r.step++;
        int const total = int(r.opponents.size());
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        r.nextAtMs = getMSTime() + m.gauntletPauseS * IN_MILLISECONDS;
        DropNodes(r, c, step);
        for (Player* p : Inside(c->GetMap()))
        {
            Rec(p, "gauntlet beaten step=" + std::to_string(step + 1) + " of=" + std::to_string(total));
            if (step + 1 < total)
                Say(p, std::to_string(step + 1) + " of " + std::to_string(total) + " beaten. The next one waits deeper inside in " +
                    std::to_string(m.gauntletPauseS) + " seconds.");
        }
        if (step + 1 >= total)
            Finish(r, c->GetMap());
    }

    void SpawnNext(Run& r, Player* p)
    {
        std::vector<Position> const spots = Spots();
        int const step = r.step;
        if (step >= int(r.opponents.size()) || step >= int(spots.size()))
            return;
        std::string out;
        uint32 const id = r.opponents[size_t(step)];
        Position pos = spots[size_t(step)];
        float const ground = p->GetMap()->GetHeight(p->GetPhaseMask(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 2.0f);
        if (ground > INVALID_HEIGHT && std::fabs(ground - pos.GetPositionZ()) < 4.0f)
            pos.Relocate(pos.GetPositionX(), pos.GetPositionY(), ground + 0.1f, pos.GetOrientation());
        Creature* c = Arpg::Monsters::SpawnGauntletOpponent(p, id, pos, out);
        if (!c)
        {
            // This one cannot be made: another one in its place.
            std::vector<uint32> const other = Arpg::Monsters::GauntletLineUp(r.level, 1, r.opponents);
            if (!other.empty())
                r.opponents[size_t(step)] = other.front();
            r.nextAtMs = getMSTime() + 2 * IN_MILLISECONDS;
            Rec(p, "gauntlet spawn failed id=" + std::to_string(id) + " " + out);
            return;
        }
        c->SetHomePosition(pos);
        r.creature = c->GetGUID().GetRawValue();
        if (step + 1 == int(r.opponents.size()))
            r.finale = c->GetGUID().GetRawValue();
        AreaTableEntry const* zone = sAreaTableStore.LookupEntry(Arpg::Monsters::SuperuniqueZone(id));
        for (Player* in : Inside(p->GetMap()))
        {
            Say(in, "Opponent " + std::to_string(step + 1) + " of " + std::to_string(r.opponents.size()) + ": " + c->GetName() +
                (zone ? " from " + std::string(zone->area_name) : std::string()) + ".", true);
            Rec(in, "gauntlet opponent step=" + std::to_string(step + 1) + " " + out);
        }
    }

    // The opponent drops the fight, walks back to its chamber and is at full health again.
    void ResetOpponent(Creature* c)
    {
        if (!c || !c->IsAlive() || !c->AI())
            return;
        c->InterruptNonMeleeSpells(false);
        if (c->IsInCombat())
            c->AI()->EnterEvadeMode();
        c->SetFullHealth();
    }

    void Revive(Run& r, Player* p, bool outside)
    {
        // Nobody else is still fighting it: a leftover hit must not pull it to the entrance.
        bool othersAlive = false;
        if (!outside)
            for (Player* in : Inside(p->GetMap()))
                othersAlive = othersAlive || in->IsAlive();
        if (!outside && !othersAlive && r.creature)
            ResetOpponent(ObjectAccessor::GetCreature(*p, ObjectGuid(uint64(r.creature))));
        if (!othersAlive)
            r.reviveMs = getMSTime();
        ++r.deaths;
        p->ResurrectPlayer(0.5f);
        p->SpawnCorpseBones();
        p->TeleportTo(GauntletMap, Entrance.GetPositionX(), Entrance.GetPositionY(), Entrance.GetPositionZ(), Entrance.GetOrientation());
        Say(p, "Back to the entrance. Your opponent has recovered too.");
        Rec(p, "gauntlet revive outside=" + std::to_string(outside ? 1 : 0) + " deaths=" + std::to_string(r.deaths));
    }

    void TickInside(Player* p, uint32 now)
    {
        uint32 const low = Low(p);
        bool const gauntlet = Arpg::Dungeons::IsGauntlet(p->GetMap());
        RunPtr const r = gauntlet ? RunHere(p) : nullptr;
        if (!r)
        {
            // In here from a Gauntlet that is gone (server restart, timed out): the instance has its stock monsters again.
            if (HomeOf(low).active && p->IsAlive())
            {
                Say(p, "The Gauntlet has closed. You are brought back to where you were.");
                GoHome(p);
            }
            return;
        }
        r->lastInsideMs = now;
        uint32 deadSince = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_pending.erase(low);
            Home& h = g_home[low];
            h.visited = r->instance;
            if (!h.active)   // walked in through the dungeon's door with an unfinished run: leaving leads back there
            {
                h.active = true;
                h.map = 1;
                h.pos = DoorOutside;
            }
            h.deadSinceMs = p->IsAlive() ? 0 : h.deadSinceMs ? h.deadSinceMs : now;
            deadSince = h.deadSinceMs;
        }
        if (!r->greeted)
        {
            r->greeted = true;
            Say(p, "Welcome to the Gauntlet: " + std::to_string(r->opponents.size()) + " opponents, one after the other.", true);
            Rec(p, "gauntlet start opponents=" + std::to_string(r->opponents.size()) + " level=" + std::to_string(r->level));
        }
        if (r->done)
            return;
        Creature* c = r->creature ? ObjectAccessor::GetCreature(*p, ObjectGuid(uint64(r->creature))) : nullptr;
        if (r->creature && !c)          // the empty map was unloaded meanwhile: the same opponent again
        {
            r->creature = 0;
            r->nextAtMs = now + 3 * IN_MILLISECONDS;
        }
        else if (c && !c->IsAlive())    // died without a player's killing blow
        {
            Beaten(*r, c);
            return;
        }
        bool anyAlive = false;
        for (Player* in : Inside(p->GetMap()))
            anyAlive = anyAlive || in->IsAlive();
        if (c && c->IsInCombat())
        {
            // Just revived with nobody left fighting: it stays in its chamber until somebody is near again.
            bool atDoor = r->reviveMs && getMSTimeDiff(r->reviveMs, now) < 5 * IN_MILLISECONDS;
            if (atDoor)
                for (Player* in : Inside(p->GetMap()))
                    atDoor = atDoor && !(in->IsAlive() && in->GetExactDist(&c->GetHomePosition()) < 45.0f);
            if (!anyAlive || atDoor)
                ResetOpponent(c);
            else
                r->fightMs = now;
        }
        if (!p->IsAlive())
        {
            if (getMSTimeDiff(deadSince, now) >= sArpgConfig.Get().m9.gauntletReviveS * IN_MILLISECONDS &&
                (!r->fightMs || getMSTimeDiff(r->fightMs, now) >= 3000) && !p->IsBeingTeleportedFar())
                Revive(*r, p, false);
            return;
        }
        if (!r->creature && now - r->nextAtMs < 0x80000000u)
            SpawnNext(*r, p);
    }

    void TickOutside(Player* p, uint32 now)
    {
        Home const h = HomeOf(Low(p));
        if (h.sendHome)
        {
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_home[Low(p)].sendHome = false;
            }
            GoHome(p);
            return;
        }
        // Released its spirit in there: no walk from the graveyard, back to the entrance once the fight is over.
        if (!h.active || p->IsAlive() || p->IsBeingTeleportedFar())
            return;
        RunPtr const r = FindRun(h.visited);
        if (!r || r->done || Expired(*r, now))
            return;
        if (!r->fightMs || getMSTimeDiff(r->fightMs, now) >= 3000)
            Revive(*r, p, true);
    }

    class ArpgGauntletPlayerScript : public PlayerScript
    {
    public:
        ArpgGauntletPlayerScript() : PlayerScript("arpg_gauntlet") { }

        void OnLogin(Player* player) override
        {
            if (!Arpg::Scaling::IsRealPlayer(player))
                return;
            Home h;
            if (QueryResult q = CharacterDatabase.PQuery("SELECT active, map, x, y, z, o, runs, best_s FROM character_arpg_gauntlet WHERE guid = %u", Low(player)))
            {
                Field* f = q->Fetch();
                h.active = f[0].GetUInt8() != 0;
                h.map = f[1].GetUInt32();
                h.pos.Relocate(f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat(), f[5].GetFloat());
                h.runs = f[6].GetUInt32();
                h.bestS = f[7].GetUInt32();
            }
            std::lock_guard<std::mutex> l(g_lock);
            h.visited = g_home[Low(player)].visited;
            g_home[Low(player)] = h;
        }

        void OnMapChanged(Player* player) override
        {
            if (!Arpg::Scaling::IsRealPlayer(player) || player->GetMapId() == GauntletMap)
                return;
            uint32 const low = Low(player);
            Home h;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto const it = g_home.find(low);
                if (it == g_home.end() || !it->second.active || !player->IsAlive())
                    return;
                // Through the dungeon's own door: to where it came from, not to Orgrimmar (on its next update).
                if (player->GetMapId() == 1 && player->GetExactDist(&DoorOutside) < 20.0f && !it->second.sendHome)
                {
                    it->second.sendHome = true;
                    return;
                }
                it->second.active = false;
                h = it->second;
            }
            SaveHome(low, h);
            // A finished run lets go of its instance, so the dungeon's door leads to the normal Ragefire Chasm again.
            if (RunPtr const r = FindRun(h.visited); r && r->done)
            {
                player->UnbindInstance(GauntletMap, DUNGEON_DIFFICULTY_NORMAL);
                if (Group* g = player->GetGroup())
                    g->UnbindInstance(GauntletMap, DUNGEON_DIFFICULTY_NORMAL);
            }
            Rec(player, "gauntlet left");
        }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (!player->IsInWorld() || !Arpg::Scaling::IsRealPlayer(player))
                return;
            uint32 const now = getMSTime();
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto const it = g_home.find(Low(player));
                if (it == g_home.end() || getMSTimeDiff(it->second.lastTickMs, now) < 500)
                    return;
                it->second.lastTickMs = now;
                if (player->GetMapId() != GauntletMap && !it->second.active && !it->second.sendHome)
                    return;
            }
            if (player->GetMapId() == GauntletMap)
                TickInside(player, now);
            else
                TickOutside(player, now);
        }

        // The kill XP of a run is capped per character, and counted for the finishing bonus.
        void OnGiveXP(Player* player, uint32& amount, Unit* victim) override
        {
            if (!victim || !amount || !Arpg::Scaling::IsRealPlayer(player) || player->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
                return;
            RunPtr const r = RunHere(player);
            if (!r || r->creature != victim->GetGUID().GetRawValue())
                return;
            // The core pays 10 % for monsters of an expansion the character has outgrown (KillRewarder 4.2.3); the opponents
            // here come from any zone of its level, so that cut is taken back.
            amount *= Arpg::Scaling::OldZoneXpFactor(player, victim);
            uint32 const next = player->GetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP), before = amount;
            amount = Arpg::Core::GauntletKillXp(amount, next, sArpgConfig.Get().m9.gauntletXpCapPct, int(r->opponents.size()));
            if (next)
                r->gotPct[Low(player)] += double(amount) * 100.0 / double(next);
            char buf[128];
            std::snprintf(buf, sizeof(buf), "gauntlet xp=%u before=%u pct=%.2f", amount, before, next ? double(amount) * 100.0 / double(next) : 0.0);
            Rec(player, buf);
        }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed || killed->GetMapId() != GauntletMap)
                return;
            RunPtr const r = FindRun(killed->GetInstanceId());
            if (r && !r->done && r->creature == killed->GetGUID().GetRawValue())
                Beaten(*r, killed);
        }
    };

    bool SpawnBlockedHook(Map* map) { return Arpg::Dungeons::IsGauntlet(map); }
}

namespace Arpg::Dungeons
{
    std::string LoadGauntletData()
    {
        std::vector<Position> spots;
        if (QueryResult r = WorldDatabase.Query("SELECT x, y, z, o FROM arpg_gauntlet_spot ORDER BY step"))
            do
            {
                Field* f = r->Fetch();
                spots.push_back({ f[0].GetFloat(), f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat() });
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_spots = std::move(spots);
        return "gauntlet spots=" + std::to_string(g_spots.size());
    }

    void InstallGauntlet()
    {
        ArpgHooks::CreatureSpawnBlocked = &SpawnBlockedHook;
        new ArpgGauntletPlayerScript();
    }

    bool IsGauntlet(Map* map)
    {
        if (!map || map->GetId() != GauntletMap)
            return false;
        bool expired = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto const it = g_runs.find(map->GetInstanceId());
            if (it != g_runs.end())
            {
                if (!Expired(*it->second, getMSTime()))
                    return true;
                expired = true;
            }
            else if (g_pending.empty())
                return false;
        }
        if (expired)
            EndRun(map->GetInstanceId());
        return StartPending(map);
    }

    bool IsGauntletFinale(Creature* c)
    {
        if (!c || c->GetMapId() != GauntletMap)
            return false;
        RunPtr const r = FindRun(c->GetInstanceId());
        return r && r->finale == c->GetGUID().GetRawValue();
    }

    float GauntletPartyHealth(Map* map)
    {
        if (!sArpgConfig.Get().m9.gauntletPartyHealth)
            return 1.0f;
        int n = 0;
        for (auto const& ref : map->GetPlayers())
            if (Player* p = ref.GetSource())
                n += p->IsGameMaster() ? 0 : 1;
        return PartyHealthGrowth(n);
    }

    int UnfinishedGauntlet(Player* player, int& total)
    {
        RunPtr const r = OpenRun(player);
        total = r ? int(r->opponents.size()) : int(Spots().size());
        return r ? int(r->step) : -1;
    }

    bool EnterGauntlet(Player* p, bool fresh, std::string& out)
    {
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        if (!m.gauntletEnabled || Spots().empty())
            out = "The Gauntlet is closed.";
        else if (int(p->GetLevel()) < m.gauntletMinLevel)
            out = "The Gauntlet opens at level " + std::to_string(m.gauntletMinLevel) + ".";
        else if (p->GetMap()->Instanceable())
            out = "Leave this place first.";
        else if (!p->IsAlive())
            out = "Not now: you are dead.";
        else if (p->IsInCombat())
            out = "Not now: you are in combat.";
        // Far teleports only: a short one (same map) waits for the client and does not stop the next teleport.
        else if (p->IsInFlight() || p->IsBeingTeleportedFar() || p->GetTransport())
            out = "Not now: you are travelling.";
        if (!out.empty())
            return false;
        uint32 const low = Low(p);
        RunPtr const open = fresh ? nullptr : OpenRun(p);
        Difficulty const normal = DUNGEON_DIFFICULTY_NORMAL;
        InstancePlayerBind* const bind = p->GetBoundInstance(GauntletMap, normal);
        if (!open)
        {
            // A new instance: this character (and its group) lets go of the last Ragefire Chasm, nothing else is reset.
            if (bind)
                p->UnbindInstance(GauntletMap, normal);
            if (Group* g = p->GetGroup())
                g->UnbindInstance(GauntletMap, normal);
            std::vector<uint32> mine;
            {
                std::lock_guard<std::mutex> l(g_lock);
                for (auto const& kv : g_runs)
                    if (kv.second->owner == low)
                        mine.push_back(kv.first);
                g_pending[low] = getMSTime();
            }
            for (uint32 i : mine)
                EndRun(i);
        }
        else if (bind && bind->save && bind->save->GetInstanceId() != open->instance)
            p->UnbindInstance(GauntletMap, normal);
        Home h;
        {
            std::lock_guard<std::mutex> l(g_lock);
            Home& hh = g_home[low];
            hh.active = true;
            hh.sendHome = false;
            hh.deadSinceMs = 0;
            hh.map = p->GetMapId();
            hh.pos = p->GetPosition();
            h = hh;
        }
        SaveHome(low, h);
        int const step = open ? int(open->step) : 0;
        if (!p->TeleportTo(GauntletMap, Entrance.GetPositionX(), Entrance.GetPositionY(), Entrance.GetPositionZ(), Entrance.GetOrientation()))
        {
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_pending.erase(low);
                g_home[low].active = false;
                h = g_home[low];
            }
            SaveHome(low, h);
            out = "The Gauntlet cannot be entered right now.";
            return false;
        }
        out = "gauntlet enter new=" + std::to_string(open ? 0 : 1) + " beaten=" + std::to_string(step);
        Rec(p, out);
        return true;
    }

    bool LeaveGauntlet(Player* p, std::string& out)
    {
        if (p->GetMapId() != GauntletMap || !HomeOf(Low(p)).active)
            out = "You are not in the Gauntlet.";
        else if (p->IsInCombat())
            out = "Not in combat.";
        else if (!p->IsAlive())
            out = "You are about to be revived at the entrance.";
        if (!out.empty())
            return false;
        GoHome(p);
        out = "gauntlet leave";
        return true;
    }

    std::string DescribeGauntlet(Player* p)
    {
        Home const h = HomeOf(Low(p));
        std::string out = "gauntlet inside=";
        RunPtr const r = RunHere(p);
        out += r ? "1" : "0";
        out += " home=" + std::to_string(h.active ? 1 : 0) + " runs=" + std::to_string(h.runs) + " best=" + std::to_string(h.bestS);
        int total = 0;
        out += " unfinished=" + std::to_string(UnfinishedGauntlet(p, total));
        if (p->GetMapId() == GauntletMap)
            out += " stock=" + std::to_string(p->GetMap()->GetCreatureBySpawnIdStore().size());
        if (!r)
            return out;
        out += " step=" + std::to_string(int(r->step)) + " of=" + std::to_string(r->opponents.size()) + " done=" + (r->done ? "1" : "0") +
            " deaths=" + std::to_string(r->deaths) + " nodes=" + std::to_string(r->nodes) + " ids=";
        for (size_t i = 0; i < r->opponents.size(); ++i)
            out += (i ? "," : "") + std::to_string(r->opponents[i]);
        Creature* c = r->creature ? ObjectAccessor::GetCreature(*p, ObjectGuid(uint64(r->creature))) : nullptr;
        if (!c)
            return out + " opponent=none";
        char buf[200];
        std::snprintf(buf, sizeof(buf), " opponent=%u level=%u hp=%u/%u fighting=%d height=%.1f dist=%d x=%.0f y=%.0f z=%.0f", c->GetEntry(), uint32(c->GetLevel()),
            c->GetHealth(), c->GetMaxHealth(), c->IsInCombat() ? 1 : 0, c->GetCollisionHeight(), int(p->GetExactDist(c)), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ());
        return out + buf;
    }

    std::string DescribeGauntletSpots(Player* p)
    {
        std::vector<Position> const spots = Spots();
        Map* map = p->GetMap();
        int bad = 0;
        std::string list;
        for (size_t i = 0; i < spots.size(); ++i)
        {
            Position const& s = spots[i];
            map->LoadGrid(s.GetPositionX(), s.GetPositionY());
            float const g = map->GetHeight(p->GetPhaseMask(), s.GetPositionX(), s.GetPositionY(), s.GetPositionZ() + 2.0f);
            float const dz = g > INVALID_HEIGHT ? s.GetPositionZ() - g : 99.0f;
            float const dry = Arpg::Monsters::SpotDryRadius(map, s, 20.0f);
            // Room: in how many of 16 directions one can stand 10 yards away.
            int room = 0;
            for (int k = 0; k < 16; ++k)
            {
                float const a = float(k) * float(M_PI) / 8.0f, x = s.GetPositionX() + 10.0f * std::cos(a), y = s.GetPositionY() + 10.0f * std::sin(a);
                float const h = map->GetHeight(p->GetPhaseMask(), x, y, s.GetPositionZ() + 5.0f);
                room += h > INVALID_HEIGHT && std::fabs(h - s.GetPositionZ()) < 5.0f && !map->IsInWater(p->GetPhaseMask(), x, y, h + 0.3f) &&
                    map->isInLineOfSight(s.GetPositionX(), s.GetPositionY(), s.GetPositionZ() + 2.0f, x, y, h + 2.0f, p->GetPhaseMask(), VMAP::ModelIgnoreFlags::Nothing);
            }
            float const next = i + 1 < spots.size() ? s.GetExactDist(&spots[i + 1]) : 0.0f;
            bool const ok = std::fabs(dz) < 2.0f && dry >= 2.0f && room >= 4 && (!next || next >= 45.0f);
            bad += ok ? 0 : 1;
            char buf[120];
            std::snprintf(buf, sizeof(buf), " [%d%s dz=%.1f dry=%.0f room=%d next=%.0f]", int(i) + 1, ok ? "" : " BAD", dz, dry, room, next);
            list += buf;
        }
        return "spots=" + std::to_string(spots.size()) + " bad=" + std::to_string(bad) + list;
    }

    bool GauntletGo(Player* p, int spot, std::string& out)
    {
        std::vector<Position> const spots = Spots();
        if (!RunHere(p) || spot < 1 || spot > int(spots.size()))
        {
            out = "not in the Gauntlet, or no such spot";
            return false;
        }
        Position const& s = spots[size_t(spot - 1)];
        p->TeleportTo(GauntletMap, s.GetPositionX() + 4.0f, s.GetPositionY(), s.GetPositionZ() + 1.0f, s.GetOrientation());
        out = "at spot " + std::to_string(spot);
        return true;
    }

    bool GauntletDie(Player* p, std::string& out)
    {
        RunPtr const r = RunHere(p);
        Creature* c = r && r->creature ? ObjectAccessor::GetCreature(*p, ObjectGuid(uint64(r->creature))) : nullptr;
        if (!c || !c->IsAlive() || !p->IsAlive())
        {
            out = "no opponent or already dead";
            return false;
        }
        c->SetHealth(c->GetMaxHealth() / 2);
        c->Kill(p);
        out = "killed by " + c->GetName();
        return true;
    }
}
