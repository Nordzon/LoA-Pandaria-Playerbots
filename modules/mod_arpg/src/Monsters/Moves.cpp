#include "Monsters/Moves.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <atomic>
#include <cmath>
#include <list>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    using Arpg::Core::MoveSkill;

    float const Pi = 3.14159265f;
    float const WindSource = 300.0f;   // the wind blows from a point this far away: the same direction everywhere near

    struct Drift
    {
        uint64 mob = 0;            // key of the monster
        uint32 token = 0;          // its skill (g_running)
        uint32 mapId = 0, instanceId = 0;
        uint32 endAt = 0;          // getMSTime
        uint32 turnAt = 0;         // Crosswind: blows the other way from here on
        bool wind = false;
        float x = 0, y = 0, z = 0; // Undertow: the monster
        float angle = 0;           // Crosswind: where it blows
        float applied = 0;         // yd/s the client has now, negative = the turned wind; 0 = none
        uint32 nextAt = 0;
    };

    std::mutex g_lock;
    std::unordered_map<uint64, uint32> g_running;    // monster -> token of its running movement skill
    std::unordered_map<uint32, Drift> g_drift;       // player guid -> drift
    std::atomic<uint32> g_drifting{ 0 };             // g_drift.size(), so idle players cost nothing
    uint32 g_token = 0;

    uint64 Key(Creature const* c)
    {
        return c->GetGUID().GetRawValue() ^ (uint64(c->GetInstanceId()) * 0x9E3779B97F4A7C15ull);
    }

    void Rec(Player* p, std::string const& what) { Arpg::TestEvents::Record(p->GetGUID().GetCounter(), what); }

    std::string Num(float v)
    {
        int const t = int(std::lround(std::fabs(v) * 10.0f));
        return std::string(v < 0.0f && t ? "-" : "") + std::to_string(t / 10) + "." + std::to_string(t % 10);
    }

    bool Running(uint64 mob, uint32 token)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_running.find(mob);
        return it != g_running.end() && it->second == token;
    }

    bool Movable(Player* p)
    {
        return p->IsAlive() && p->IsInWorld() && !p->IsBeingTeleported() && !p->IsInFlight() && !p->GetVehicle() && !p->GetTransport();
    }

    // How far along `angle` the way is clear: no wall, no ledge or steep step, no water (unless already in it). At most `want`.
    float ClearWay(Player* p, float angle, float want)
    {
        Map const* map = p->GetMap();
        bool const wet = p->IsInWater();
        float const step = 1.5f;
        float good = 0.0f, z = p->GetPositionZ();
        while (good < want)
        {
            float const d = std::min(want, good + step);
            float const x = p->GetPositionX() + d * std::cos(angle), y = p->GetPositionY() + d * std::sin(angle);
            float const g = map->GetHeight(p->GetPhaseMask(), x, y, z + 2.5f);
            if (g <= INVALID_HEIGHT || std::fabs(g - z) > step)
                break;
            if ((!wet && map->IsInWater(p->GetPhaseMask(), x, y, g + 0.3f)) || !p->IsWithinLOS(x, y, g + 2.0f))
                break;
            good = d;
            z = g;
        }
        return good;
    }

    void Shock(Player* p, Creature* c)
    {
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        float const way = ClearWay(p, c->GetAngle(p), m.movePushYards);
        if (way < 4.0f)
        {
            Rec(p, "move shockwave skipped way=" + Num(way));
            return;
        }
        float const up = 8.0f, airTime = 2.0f * up / 19.29f;   // a hop of 1.7 yd height, 0.8 s
        p->KnockbackFrom(c->GetPositionX(), c->GetPositionY(), way / airTime, up);
        Rec(p, "move shockwave yards=" + Num(way));
    }

    void Blink(Player* p)
    {
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        float angle = 0.0f, way = 0.0f;
        for (int i = 0; i < 12 && way < m.moveBlinkMin; ++i)
        {
            float const a = frand(0.0f, 2.0f * Pi), w = ClearWay(p, a, frand(m.moveBlinkMin, m.moveBlinkMax));
            if (w > way)
            {
                way = w;
                angle = a;
            }
        }
        if (way < 4.0f)
        {
            Rec(p, "move displace skipped way=" + Num(way));
            return;
        }
        float const x = p->GetPositionX() + way * std::cos(angle), y = p->GetPositionY() + way * std::sin(angle);
        float const z = p->GetMap()->GetHeight(p->GetPhaseMask(), x, y, p->GetPositionZ() + 15.0f);
        p->NearTeleportTo(x, y, (z <= INVALID_HEIGHT ? p->GetPositionZ() : z) + 0.3f, p->GetOrientation());
        Rec(p, "move displace yards=" + Num(way));
    }

    void SetForce(Player* p, Drift& d, float speed)
    {
        if (p->HasForcedMovement())
            p->SendApplyMovementForce(false, Position());
        d.applied = speed;
        if (speed == 0.0f)
            return;
        Position src(d.x, d.y, d.z);
        if (d.wind)
        {
            float const a = d.angle + (speed < 0.0f ? Pi : 0.0f);
            src.Relocate(p->GetPositionX() + WindSource * std::cos(a), p->GetPositionY() + WindSource * std::sin(a), p->GetPositionZ());
        }
        p->SendApplyMovementForce(true, src, std::fabs(speed));   // positive = towards the point
    }

    class ArpgMovesPlayerScript : public PlayerScript
    {
    public:
        ArpgMovesPlayerScript() : PlayerScript("arpg_superunique_moves") { }

        void OnUpdate(Player* p, uint32 /*diff*/) override
        {
            if (!g_drifting.load(std::memory_order_relaxed) || !p)
                return;
            uint32 const now = getMSTime(), id = p->GetGUID().GetCounter();
            Drift d;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_drift.find(id);
                if (it == g_drift.end() || int32(now - it->second.nextAt) < 0)
                    return;
                it->second.nextAt = now + 150;
                d = it->second;
            }
            if (int32(now - d.endAt) >= 0 || !Movable(p) || p->GetMapId() != d.mapId || p->GetInstanceId() != d.instanceId || !Running(d.mob, d.token))
            {
                SetForce(p, d, 0.0f);
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_drift.erase(id);
                    g_drifting = uint32(g_drift.size());
                }
                Rec(p, "move drift end");
                return;
            }
            Arpg::M9Settings const m = sArpgConfig.Get().m9;
            float speed = p->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED) ? 0.0f :
                Arpg::Core::DriftSpeed(d.wind ? m.moveWindSpeed : m.movePullSpeed, p->GetSpeed(MOVE_RUN), m.moveMaxSpeedPct);
            if (d.wind && int32(now - d.turnAt) >= 0)
                speed = -speed;
            if (!d.wind)   // at the monster's feet the suction lets go, or it would shake the player to and fro
            {
                float const dist = std::hypot(p->GetPositionX() - d.x, p->GetPositionY() - d.y);
                if (dist < (d.applied > 0.0f ? 2.0f : 3.5f))
                    speed = 0.0f;
            }
            // Again only when it changed: turned, slowed, rooted, sped up.
            if (std::fabs(speed - d.applied) > 0.25f || (speed == 0.0f && (d.applied != 0.0f || p->HasForcedMovement())))
            {
                SetForce(p, d, speed);
                Rec(p, std::string("move drift kind=") + (d.wind ? "wind" : "pull") + " speed=" + Num(speed));
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_drift.find(id);
                if (it != g_drift.end() && it->second.token == d.token)
                    it->second.applied = d.applied;
            }
        }

        void OnLogout(Player* p) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (p && g_drift.erase(p->GetGUID().GetCounter()))
                g_drifting = uint32(g_drift.size());
        }
    };

    // The target and its real group members near the monster.
    std::vector<Player*> Moved(Player* target, Creature* c)
    {
        std::vector<Player*> out;
        std::list<Player*> players;
        c->GetPlayerListInGrid(players, 40.0f);
        for (Player* p : players)
            if (Movable(p) && (p == target || (target && !p->IsGameMaster() && p->IsInSameGroupWith(target) && Arpg::Scaling::IsRealPlayer(p))))
                out.push_back(p);
        return out;
    }
}

namespace Arpg::Monsters
{
    void InstallMoves() { new ArpgMovesPlayerScript(); }

    void StartMove(Player* target, Creature* c, Core::MoveSkill move, uint32 castMs)
    {
        if (!target || !c || move == Core::MoveSkill::None)
            return;
        Arpg::M9Settings const m = sArpgConfig.Get().m9;
        uint64 const key = Key(c);
        uint32 token = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (g_running.size() > 500)
                g_running.clear();
            token = g_running[key] = ++g_token;
        }
        if (move == Core::MoveSkill::Undertow || move == Core::MoveSkill::Crosswind)
        {
            bool const wind = move == Core::MoveSkill::Crosswind;
            // From the left or the right of the line to the monster.
            float const side = c->GetAngle(target) + (urand(0, 1) ? Pi / 2.0f : -Pi / 2.0f);
            uint32 const now = getMSTime();
            for (Player* p : Moved(target, c))
            {
                Drift d;
                d.mob = key;
                d.token = token;
                d.mapId = p->GetMapId();
                d.instanceId = p->GetInstanceId();
                d.endAt = now + castMs;
                d.turnAt = now + castMs / 2;
                d.wind = wind;
                d.x = c->GetPositionX();
                d.y = c->GetPositionY();
                d.z = c->GetPositionZ();
                d.angle = side;
                d.nextAt = now;
                std::lock_guard<std::mutex> l(g_lock);
                g_drift[p->GetGUID().GetCounter()] = d;
                g_drifting = uint32(g_drift.size());
            }
            return;
        }
        ObjectGuid const cg = c->GetGUID(), tg = target->GetGUID();
        c->Schedule(Milliseconds(Core::MoveAtMs(castMs, m.moveReactMs)), [cg, tg, key, token, move](Unit* u)
        {
            Creature* cc = u ? u->ToCreature() : nullptr;
            if (!cc || cc->GetGUID() != cg || !cc->IsAlive() || !Running(key, token))
                return;
            for (Player* p : Moved(ObjectAccessor::GetPlayer(*cc, tg), cc))
                if (move == Core::MoveSkill::Shockwave)
                    Shock(p, cc);
                else
                    Blink(p);
        });
    }

    void EndMove(Creature* c)
    {
        if (!c)
            return;
        std::lock_guard<std::mutex> l(g_lock);
        g_running.erase(Key(c));   // the players' own update takes the drift away
    }
}
