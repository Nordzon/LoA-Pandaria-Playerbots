#include "Monsters/Superuniques.h"
#include "Monsters/Mechanics.h"
#include "Monsters/Lob.h"
#include "Monsters/Champions.h"
#include "Core/DropTable.h"
#include "Core/Difficulty.h"
#include "Character/Difficulty.h"
#include "Core/Gauntlet.h"
#include "Dungeons/Gauntlet.h"

#include <algorithm>
#include <cmath>

#include "ArpgConfig.h"
#include "Core/LootSubstitution.h"
#include "Core/MonsterBands.h"
#include "Core/Pity.h"
#include "Core/SuperuniqueRotation.h"
#include "Loot/PersonalLoot.h"
#include "Loot/BossPity.h"
#include "Loot/Substitution.h"
#include "Loot/Uniques.h"
#include "Loot/ZoneLevels.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "DatabaseEnv.h"
#include "LootMgr.h"
#include "DBCStores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "World.h"
#include "CellImpl.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Core/ChampionCamps.h"
#include "Chat.h"
#include "DBCStores.h"
#include <cmath>
#include <unordered_set>

#include <algorithm>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>

namespace
{
    struct Def { uint32 id, zone, entry, kit, weight; uint32 uniqueId = 0; };
    struct Point { uint32 map; float x, y, z, o; };
    struct Ability { uint32 spell; uint8 kind; uint32 everyMs; uint32 damagePct; uint8 minLevel; };

    struct Live
    {
        uint32 id = 0;
        uint64 guid = 0;
        uint32 mapId = 0;                  // a player's tick only checks creatures on its own map
        uint32 instanceId = 0;             // m83: the Gauntlet's instance, 0 = open world
        Arpg::Core::MonsterBand band;
        std::vector<Ability> abilities;
        std::vector<uint32> lastUse;       // getMSTime per ability
        uint64 square = 0;                 // m10-superunique-squares: its square (0 = one of the zone's own)
        int healthStep = 0;                // m57: the health slider's step it was made with; its rewards follow this
        uint8 level = 0;                   // Pin's numbers without that step
        float healthMult = 1.0f, damageMult = 1.0f;
        uint32 lastNearS = 0;              // game time a real player was last within two squares
    };

    // m10-superunique-squares (owner 2026-11-29 "too sparse in large zones"): each square the player is in holds one.
    struct SquareState { uint32 slot = 0; uint32 readyAtS = 0; };

    struct ZoneState
    {
        std::map<uint32, Live> alive;      // slot -> live creature (slot = superunique id; square ones 0x80000000+)
        uint32 respawnAt = 0;              // getMSTime; 0 = now
        uint32 lastKilled = 0;
        uint32 lastPlayerSeen = 0;
    };

    std::mutex g_lock;
    std::unordered_map<uint32, Def> g_defs;                          // id -> def
    std::unordered_map<uint32, std::vector<uint32>> g_pools;         // zone -> ids
    std::unordered_map<uint32, std::vector<Point>> g_points;         // id -> spawn points
    std::unordered_map<uint32, std::vector<Ability>> g_kits;         // kit -> abilities by slot
    std::vector<Arpg::Core::MonsterBand> g_bands;
    std::unordered_map<uint32, ZoneState> g_zones;                   // zone -> state
    std::unordered_map<uint64, std::pair<uint32, uint32>> g_byGuid;  // creature guid -> (zone, id)
    std::unordered_map<uint32, uint64> g_lastKilledBy;               // player guid -> corpse guid
    std::unordered_map<uint32, uint32> g_lastTick;                   // player guid -> getMSTime
    std::unordered_map<uint64, SquareState> g_squares;               // square key -> its Superunique
    struct Announced { std::string kind; uint64 counter = 0; };
    std::unordered_map<uint32, std::unordered_map<uint64, Announced>> g_alerted;   // player guid -> announced creatures
    std::unordered_map<uint32, std::pair<float, float>> g_alertRanges;          // player guid -> (alert, leave) yards
    std::unordered_map<uint32, uint32> g_lastRareScan;               // player guid -> getMSTime of the last rare scan
    uint32 g_nextSlot = 0;
    std::unordered_set<uint32> g_offGround;                          // m83: monsters that only fly or swim (creature_template_movement)

    // m83: the key of g_zones for where the player stands: its zone, or its Gauntlet instance (a pseudo zone without a pool).
    uint32 ZoneKey(uint32 instanceId) { return 0x80000000u | instanceId; }
    uint32 ZoneKeyOf(Player* p) { return p->GetMap()->Instanceable() ? ZoneKey(p->GetInstanceId()) : p->GetZoneId(); }

    uint32 Rand(uint32 n) { return n ? urand(0, n - 1) : 0u; }

    // m61: water (or lava) more than 0.3 yd deep at x, y, not further than 15 yd below z (a lake under a cliff does not count).
    bool WetAt(Map* map, float x, float y, float z)
    {
        float const g = map->GetHeight(x, y, z + 8.0f, true, 60.0f);
        LiquidData data;
        if (!map->IsInWater(PHASEMASK_NORMAL, x, y, g > INVALID_HEIGHT ? g + 0.3f : z, &data))
            return false;
        return data.level > z - 15.0f;
    }

    // Yards to the nearest water around the spot, looked at up to `want` (rings of 2.5 yd, a sample every 4 yd = one water cell).
    float DryRadius(Map* map, Position const& pos, float want)
    {
        if (WetAt(map, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ()))
            return 0.0f;
        for (float r = std::min(2.5f, want), last = 0.0f; ; r = std::min(r + 2.5f, want))
        {
            int const n = std::max(8, int(std::ceil(2.0f * float(M_PI) * r / 4.0f)));
            for (int i = 0; i < n; ++i)
            {
                float const a = 2.0f * float(M_PI) * float(i) / float(n);
                if (WetAt(map, pos.GetPositionX() + r * std::cos(a), pos.GetPositionY() + r * std::sin(a), pos.GetPositionZ()))
                    return last;
            }
            last = r;
            if (r >= want)
                return want;
        }
    }

    // The nearest dry, level, open-air ground within 60 yd of a wet spot.
    bool DryNear(Map* map, Position& pos, float want)
    {
        for (float r = 10.0f; r <= 60.0f; r += 10.0f)
            for (int i = 0, n = int(r / 10.0f) * 8; i < n; ++i)
            {
                float const a = 2.0f * float(M_PI) * float(i) / float(n);
                float const x = pos.GetPositionX() + r * std::cos(a), y = pos.GetPositionY() + r * std::sin(a);
                float const g = map->GetHeight(x, y, pos.GetPositionZ() + 15.0f, true, 30.0f);
                if (g <= INVALID_HEIGHT || std::fabs(g - pos.GetPositionZ()) > 15.0f || !map->IsOutdoors(x, y, g + 1.0f))
                    continue;
                bool level = true;
                for (int k = 0; k < 4 && level; ++k)
                {
                    float const h = map->GetHeight(x + 3.0f * std::cos(k * float(M_PI) / 2.0f), y + 3.0f * std::sin(k * float(M_PI) / 2.0f), g + 3.0f);
                    level = h > INVALID_HEIGHT && std::fabs(h - g) < 2.0f;
                }
                Position at;
                at.Relocate(x, y, g + 0.1f, pos.GetOrientation());
                if (level && DryRadius(map, at, want) >= want)
                {
                    pos = at;
                    return true;
                }
            }
        return false;
    }

    void Rec(Player* p, std::string const& line)
    {
        if (p && Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), line);
    }

    // m57: the health slider changed (or other players came near): a Superunique nobody fights yet gets the new health. Once in a
    // fight or hurt it stays as it is, and so do its rewards.
    void FollowHealthSlider(Player* p, Creature* c)
    {
        Arpg::Settings const s = sArpgConfig.Get();
        if (c->IsInCombat() || c->GetHealth() < c->GetMaxHealth() || !Arpg::Scaling::IsRealPlayer(p) || !c->IsWithinDistInMap(p, s.scaleRadius))
            return;
        int const step = Arpg::Character::DifficultyNear(c, p).superunique;
        Live lv;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_byGuid.find(c->GetGUID().GetRawValue());
            if (it == g_byGuid.end())
                return;
            Live& live = g_zones[it->second.first].alive[it->second.second];
            if (live.healthStep == step)
                return;
            live.healthStep = step;
            lv = live;
        }
        Arpg::Scaling::Pin(c, lv.level, lv.healthMult * Arpg::Core::SuHealthOf(s.superuniqueHealth, step).healthMult, lv.damageMult);
        Rec(p, "superunique health id=" + std::to_string(lv.id) + " step=" + std::to_string(step) + " hp=" + std::to_string(c->GetMaxHealth()));
    }

    // Builds the live state and spawns the creature at `pos` (grid loaded first; kept active so it isn't unloaded).
    bool Spawn(Player* p, uint32 zone, uint32 id, Position const& pos, std::string& out, uint32 slot = 0, uint64 square = 0,
        Creature** made = nullptr)
    {
        Def def;
        std::vector<Ability> kit;
        Arpg::Core::MonsterBand band;
        // m35: the real players near the player: average level, difficulty and tier (BALANCE §17).
        Arpg::Character::DifficultyGroup const group = Arpg::Character::DifficultyNear(p, p);
        int const groupLevel = std::max(1, group.level);
        bool const gauntlet = Arpg::Dungeons::IsGauntlet(p->GetMap());   // m83: stands still, no zone cap, the dungeon slider
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto d = g_defs.find(id);
            if (d == g_defs.end()) { out = "unknown superunique " + std::to_string(id); return false; }
            def = d->second;
            kit = g_kits[def.kit];
            Arpg::Core::MonsterBand const* b = Arpg::Core::BandFor(g_bands, Arpg::Core::MonsterKind::Superunique, groupLevel);
            if (!b) { out = "no superunique band"; return false; }
            band = *b;
        }
        Map* map = p->GetMap();
        map->LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        // Tag (owner 2026-11-22): its "Unique <name>" copy (Rare Elite portrait) when the copy exists.
        Arpg::Settings const& ts = sArpgConfig.Get();
        uint32 entry = ts.superuniqueEntryOffset && sObjectMgr->GetCreatureTemplate(def.entry + ts.superuniqueEntryOffset)
            ? def.entry + ts.superuniqueEntryOffset : def.entry;
        TempSummon* c = map->SummonCreature(entry, pos);
        if (!c) { out = "could not spawn entry " + std::to_string(def.entry); return false; }
        c->setActive(true, ActiveFlags::Script);
        // A pool creature of the player's own side (Apothecary Falthis, Forsaken, in Ashenvale for a Horde player - owner
        // 2026-11-29 "cannot target"): a Superunique is always a fight, so it turns hostile.
        if (!p->IsValidAttackTarget(c) || p->GetReactionTo(c) >= REP_FRIENDLY)
            c->SetFaction(14);
        if (uint32 glow = sArpgConfig.Get().superuniqueVisualAura)   // owner pick 2026-11-26 (117230 "Empowered")
            c->AddAura(glow, c);
        // Patrol (m3 3.4): roams around its spawn point instead of standing still.
        Arpg::Settings const& ps = sArpgConfig.Get();
        // m61: it roams only as far as the water distance is kept.
        float const water = ps.m9.suWaterDistance;
        float const patrol = water > 0.0f && ps.superuniquePatrolRadius > 0.0f
            ? std::max(0.0f, DryRadius(map, pos, water + ps.superuniquePatrolRadius) - water) : ps.superuniquePatrolRadius;
        if (patrol > 0.0f && !gauntlet)
        {
            c->SetWanderDistance(patrol);
            c->SetDefaultMovementType(RANDOM_MOTION_TYPE);
            c->GetMotionMaster()->MoveRandom(patrol);
        }
        Arpg::Settings const& s = sArpgConfig.Get();
        int effective = gauntlet ? groupLevel : Arpg::Core::LootLevel(groupLevel, Arpg::Loot::ZoneLevelsFor(zone, c->GetAreaId()), s.scaleZoneCapAbove, false);
        int const difficulty = gauntlet ? Arpg::Character::InstanceDifficulty(map) : group.difficulty;
        uint8 level = uint8(std::max<int>(c->GetLevel(), Arpg::Core::MonsterLevel(band, effective, int(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)),
            difficulty, s.difficultyEnabled ? s.difficultyMaxAbove : 0)));
        // A creature whose template health multiplier is huge (scripted event monsters, world-boss rares: Darkened Horror x272,
        // Garr x150) counts as at most Arpg.Superunique.MaxHealthMod before our band multiplier (owner 2026-11-28: 232k hp
        // Superunique on the Wandering Isle).
        float const maxMod = s.m9.specialMaxHealthMod;
        float const modCap = (maxMod > 0.0f && c->GetCreatureTemplate()->ModHealth > maxMod) ? maxMod / c->GetCreatureTemplate()->ModHealth : 1.0f;
        float const healthMult = band.healthMult * modCap * Arpg::Core::TierMult(group.tier, s.difficultyTierHealthPct) *
            (gauntlet ? Arpg::Dungeons::GauntletPartyHealth(map) : 1.0f);
        float const damageMult = band.damageMult * Arpg::Core::TierMult(group.tier, s.difficultyTierDamagePct);
        Arpg::Scaling::Pin(c, level, healthMult * Arpg::Core::SuHealthOf(s.superuniqueHealth, group.superunique).healthMult, damageMult);
        // Bigger than its kin outdoors only: indoors (a lair inside a building or cave) it keeps its normal size.
        bool const outdoors = map->IsOutdoors(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 1.0f);
        if (gauntlet)
        {
            float const tall = c->GetCollisionHeight();
            if (s.m9.gauntletMaxHeight > 0.0f && tall > s.m9.gauntletMaxHeight)
                c->SetObjectScale(c->GetObjectScale() * s.m9.gauntletMaxHeight / tall);
        }
        else if (s.superuniqueScale > 0.0f && outdoors)
            c->SetObjectScale(c->GetObjectScale() * s.superuniqueScale);
        if (made)
            *made = c;
        Live live;
        live.id = id;
        live.guid = c->GetGUID().GetRawValue();
        live.mapId = map->GetId();
        live.instanceId = map->Instanceable() ? map->GetInstanceId() : 0;
        live.band = band;
        live.healthStep = group.superunique;
        live.level = level;
        live.healthMult = healthMult;
        live.damageMult = damageMult;
        live.square = square;
        live.lastNearS = uint32(GameTime::GetGameTime());
        int count = band.affixMin + int(Rand(uint32(std::max(0, band.affixMax - band.affixMin) + 1)));
        // m13: two targeted skills from the pool (stable per Superunique) + a stun from level 60; the kit only without a pool.
        std::vector<Arpg::Monsters::PoolSkill> const pool = Arpg::Monsters::SkillsFor(id, int(p->GetLevel()));
        for (Arpg::Monsters::PoolSkill const& ps2 : pool)
            live.abilities.push_back({ ps2.spell, ps2.kind, ps2.everyMs, ps2.damagePct, ps2.minLevel });
        if (pool.empty())
            for (Ability const& a : kit)
                if (int(live.abilities.size()) < count && a.minLevel <= p->GetLevel())
                    live.abilities.push_back(a);
        live.lastUse.assign(live.abilities.size(), 0u);    // 0 = ready: the first ability goes off as the fight starts
        {
            std::lock_guard<std::mutex> l(g_lock);
            uint32 const key = slot ? slot : id;
            g_zones[zone].alive[key] = live;
            g_byGuid[live.guid] = { zone, key };
        }
        out = std::string(square ? "square " : "") + "superunique id=" + std::to_string(id) + " entry=" + std::to_string(def.entry) + " level=" + std::to_string(level) +
            " band=" + std::to_string(band.minPlayerLevel) + " hp=" + std::to_string(c->GetMaxHealth()) + " abilities=" +
            std::to_string(live.abilities.size()) + " " + Arpg::Monsters::DescribeMechanics(id) + " outdoors=" + (outdoors ? "1" : "0") +
            " scale=" + std::to_string(c->GetObjectScale()).substr(0, 4) + " health_step=" + std::to_string(group.superunique);
        Rec(p, "spawn " + out);
        // Zone announce (m3 3.4): everyone in the zone learns a Superunique is about.
        if (sArpgConfig.Get().superuniqueAnnounce && !gauntlet)
        {
            std::string text = "|cffff8000" + c->GetName() + "|r stalks " + (c->GetAreaId() && sAreaTableStore.LookupEntry(c->GetAreaId())
                ? std::string(sAreaTableStore.LookupEntry(c->GetAreaId())->area_name) : std::string("the zone")) + "!";
            sWorld->SendZoneText(zone, text.c_str());
            Rec(p, "superunique announce " + text);
        }
        return true;
    }

    uint32 PickNext(uint32 zone, bool allowRepeat = false)
    {
        std::vector<Arpg::Core::SuperuniqueCandidate> pool;
        std::vector<uint32> alive;
        uint32 last = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (uint32 id : g_pools[zone])
                pool.push_back({ id, g_defs[id].weight });
            ZoneState& z = g_zones[zone];
            for (auto const& kv : z.alive)
                alive.push_back(kv.second.id);
            last = z.lastKilled;
        }
        uint32 id = Arpg::Core::NextSuperunique(pool, last, alive, &Rand);
        if (!id && allowRepeat)
            id = Arpg::Core::NextSuperunique(pool, 0, {}, &Rand);
        return id;
    }

    // One of the points at random that is far enough from water; if all are wet, dry ground near one of them. (m61)
    bool PickDry(Map* map, std::vector<Point> pts, Position& pos)
    {
        float const want = sArpgConfig.Get().m9.suWaterDistance;
        for (size_t i = 0; i < pts.size(); ++i)
        {
            std::swap(pts[i], pts[i + Rand(uint32(pts.size() - i))]);
            pos.Relocate(pts[i].x, pts[i].y, pts[i].z, pts[i].o);
            if (want <= 0.0f || DryRadius(map, pos, want) >= want)
                return true;
        }
        for (Point const& pt : pts)
        {
            pos.Relocate(pt.x, pt.y, pt.z, pt.o);
            if (DryNear(map, pos, want))
                return true;
        }
        return false;
    }

    bool RandomPoint(uint32 id, Map* map, Position& pos)
    {
        std::vector<Point> pts;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (Point const& pt : g_points[id])
                if (pt.map == map->GetId())
                    pts.push_back(pt);
        }
        return PickDry(map, std::move(pts), pos);
    }

    // Caller holds g_lock. A square's Superunique is gone: killed (or vanished) -> its square waits SquareRespawn; left behind
    // (despawned) -> the square may get one again at once when someone comes back.
    void FreeSquare(Live const& lv, bool killed)
    {
        if (!lv.square)
            return;
        SquareState& sq = g_squares[lv.square];
        sq.slot = 0;
        sq.readyAtS = killed ? uint32(GameTime::GetGameTime()) + sArpgConfig.Get().m9.suSquareRespawnS : 0;
    }

    // A spot for a square's Superunique: the pool's own point in this square if one is free (the rare's real lair), else next
    // to a random monster of the square near the player (not on top of the player). False: nothing suitable here.
    bool SquareSpot(Player* p, uint32 zone, uint64 square, float size, uint32& id, Position& pos)
    {
        std::vector<std::pair<uint32, Point>> own;
        {
            std::lock_guard<std::mutex> l(g_lock);
            std::vector<uint32> alive;
            for (auto const& kv : g_zones[zone].alive)
                alive.push_back(kv.second.id);
            for (uint32 pid : g_pools[zone])
                if (std::find(alive.begin(), alive.end(), pid) == alive.end() && g_defs[pid].weight)
                    for (Point const& pt : g_points[pid])
                        if (pt.map == p->GetMapId() && Arpg::Core::CampKey(pt.map, pt.x, pt.y, size) == square)
                            own.push_back({ pid, pt });
        }
        float const dry = sArpgConfig.Get().m9.suWaterDistance;
        while (!own.empty())
        {
            size_t const i = Rand(uint32(own.size()));
            id = own[i].first;
            if (PickDry(p->GetMap(), { own[i].second }, pos))
                return true;
            own.erase(own.begin() + i);
        }
        float const radius = std::min(size, 150.0f);
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, radius);
        std::vector<Creature*> spots;
        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            if (!c || !c->IsAlive() || c->IsInCombat() || c->IsSummon() || c->IsTrigger() || c->IsCivilian() || c->IsPet())
                continue;
            CreatureTemplate const* t = c->GetCreatureTemplate();
            if (!t || t->type == CREATURE_TYPE_CRITTER || t->rank > CREATURE_ELITE_ELITE || t->npcflag || t->npcflag2 || c->IsDungeonBoss())
                continue;
            if (!p->IsValidAttackTarget(c) || p->GetReactionTo(c) >= REP_FRIENDLY || p->GetDistance(c) < 40.0f)
                continue;
            if (Arpg::Core::CampKey(c->GetMapId(), c->GetPositionX(), c->GetPositionY(), size) != square)
                continue;
            // Owner 2026-12-02: a Superunique took the spot of a loose vehicle rider spawned in mid-air (Gnome Wing Commander
            // without its bomber): the client drew it on the ground, the server kept it in the air -> "out of range".
            // Only monsters standing on the ground give a spot.
            float ground = c->GetMap()->GetHeight(c->GetPhaseMask(), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ() + 2.0f);
            if (ground == INVALID_HEIGHT || std::fabs(c->GetPositionZ() - ground) > 4.0f || c->IsFlying())
                continue;
            // Owner 2026-12-13: Anathemus (a giant, x1.4) appeared inside a building, bigger than the room. A borrowed spot
            // has to be outdoors (no WMO roof); the rare's own lair points may still be indoors.
            if (!c->GetMap()->IsOutdoors(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ() + 1.0f))
                continue;
            spots.push_back(c);
        }
        id = 0;   // the rotation picks
        for (int tries = 0; !spots.empty() && tries < 20; ++tries)
        {
            size_t const i = Rand(uint32(spots.size()));
            Creature* at = spots[i];
            pos.Relocate(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ(), at->GetOrientation());
            if (dry <= 0.0f || DryRadius(p->GetMap(), pos, dry) >= dry)
                return true;
            spots.erase(spots.begin() + i);
        }
        return false;
    }

    void Despawn(Player* p, uint64 guid)
    {
        if (Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(guid)))
            if (c->IsAlive())
            {
                c->setActive(false, ActiveFlags::Script);
                c->DespawnOrUnsummon();
            }
        Arpg::Scaling::Forget(guid);
    }

    // Per real player, once a second: keep the player's zone populated, despawn the ones of zones on this map nobody is in,
    // and run the abilities of a Superunique fighting this player.
    void Tick(Player* p)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        bool const instanced = p->GetMap()->Instanceable();
        if (!s.superuniqueEnabled || (instanced && !Arpg::Dungeons::IsGauntlet(p->GetMap())))
            return;
        uint32 const instanceId = instanced ? p->GetInstanceId() : 0;
        uint32 now = getMSTime();
        uint32 key = p->GetGUID().GetCounter();
        uint32 zone = ZoneKeyOf(p);   // in the Gauntlet: no pool, so nothing spawns here by itself
        int target = 0;
        int aliveCount = 0;
        bool due = false;
        std::vector<std::pair<uint32, uint64>> check;    // (zone, guid) of everything we track on this map
        uint32 const nowS = uint32(GameTime::GetGameTime());
        float const sqSize = s.m9.suSquareSize;
        {
            std::lock_guard<std::mutex> l(g_lock);
            uint32& last = g_lastTick[key];
            if (last && getMSTimeDiff(last, now) < 1000)
                return;
            last = now;
            auto pool = g_pools.find(zone);
            if (pool != g_pools.end())
            {
                std::vector<Arpg::Core::SuperuniqueCandidate> c;
                for (uint32 id : pool->second)
                    c.push_back({ id, g_defs[id].weight });
                target = Arpg::Core::TargetAliveCount(c, s.superuniquePerZone);
                ZoneState& z = g_zones[zone];
                z.lastPlayerSeen = now;
                aliveCount = int(std::count_if(z.alive.begin(), z.alive.end(), [](auto const& kv) { return !kv.second.square; }));
                due = z.respawnAt == 0 || int32(now - z.respawnAt) >= 0;
            }
            // Only this player's map: a creature on another continent isn't found from here and must not count as gone
            // (friends on different continents, 2026-11-27).
            for (auto& zs : g_zones)
                for (auto& kv : zs.second.alive)
                    if (kv.second.mapId == p->GetMapId() && kv.second.instanceId == instanceId)
                        check.push_back({ zs.first, kv.second.guid });
        }
        // Drop what vanished (despawned, grid unloaded, killed without a player kill) and empty zones nobody visits.
        for (auto const& zc : check)
        {
            Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(zc.second));
            bool gone = !c || !c->IsAlive();
            bool abandoned = false;
            {
                std::lock_guard<std::mutex> l(g_lock);
                ZoneState& z = g_zones[zc.first];
                abandoned = zc.first != zone && z.lastPlayerSeen && getMSTimeDiff(z.lastPlayerSeen, now) > 120000;
                // A square's Superunique: kept while a real player is within two squares, despawned once left behind.
                auto it = g_byGuid.find(zc.second);
                if (it != g_byGuid.end())
                {
                    Live& lv = z.alive[it->second.second];
                    if (lv.square && sqSize > 0.0f)
                    {
                        if (c && c->GetMapId() == p->GetMapId() && p->GetExactDist2d(c) <= sqSize * 2.0f)
                            lv.lastNearS = nowS;
                        else if (Arpg::Core::SquareAbandoned(lv.lastNearS, nowS, s.m9.suSquareLeaveS))
                            abandoned = true;
                    }
                }
            }
            if (c && c->GetMapId() != p->GetMapId())
                continue;
            if (!gone && !abandoned)
                FollowHealthSlider(p, c);
            if (gone || abandoned)
            {
                if (abandoned && !gone)
                    Despawn(p, zc.second);
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_byGuid.find(zc.second);
                if (it != g_byGuid.end())
                {
                    ZoneState& gz = g_zones[it->second.first];
                    Live const lv = gz.alive[it->second.second];
                    gz.alive.erase(it->second.second);
                    if (lv.square)
                        FreeSquare(lv, gone);
                    else if (gone)   // killed by a guard/bot/other creature: same rotation and delay as a player kill
                    {
                        gz.lastKilled = it->second.second;
                        gz.respawnAt = now + sArpgConfig.Get().superuniqueRespawnDelaySec * IN_MILLISECONDS;
                    }
                    g_byGuid.erase(it);
                }
            }
        }
        {
            std::lock_guard<std::mutex> l(g_lock);
            aliveCount = int(g_zones[zone].alive.size());
        }
        // Test characters pull in no Superuniques while a test asks for it (Arpg.Superunique.TestNoSpawn).
        bool const quiet = s.m9.suTestNoSpawn && p->GetName().rfind("Arpgtest", 0) == 0;
        if (target > 0 && aliveCount < target && due && !quiet)
            if (uint32 id = PickNext(zone))
            {
                Position pos;
                std::string out;
                if (RandomPoint(id, p->GetMap(), pos) && Spawn(p, zone, id, pos, out))
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_zones[zone].respawnAt = 0;
                }
                else   // on another map, or only water around: another one in 30 s
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_zones[zone].respawnAt = std::max<uint32>(1, now + 30 * IN_MILLISECONDS);
                }
            }
        // Squares (m10-superunique-squares): the square the player stands in holds one of the zone's Superuniques.
        if (sqSize > 0.0f && target > 0 && !quiet)
        {
            uint64 const square = Arpg::Core::CampKey(p->GetMapId(), p->GetPositionX(), p->GetPositionY(), sqSize);
            bool want;
            {
                std::lock_guard<std::mutex> l(g_lock);
                SquareState const& sq = g_squares[square];
                want = Arpg::Core::CampWantsChampion(sq.slot != 0, nowS, sq.readyAtS, 1, 1);
            }
            uint32 id = 0;
            Position pos;
            if (want && SquareSpot(p, zone, square, sqSize, id, pos))
            {
                if (!id)
                    id = PickNext(zone, true);
                uint32 slot;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    slot = 0x80000000u | (++g_nextSlot & 0x7FFFFFFFu);
                }
                std::string out;
                if (id && Spawn(p, zone, id, pos, out, slot, square))
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_squares[square].slot = slot;
                }
            }
            else if (want)
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_squares[square].readyAtS = nowS + 30;   // nothing to stand next to here (water, town): look again later
            }
        }

        // Unique alert (m10-unique-alert): the first time a live Superunique is within the player's alert distance.
        float range = 0.0f, leaveRange = 0.0f;
        Arpg::Monsters::GetAlertRanges(p, range, leaveRange);
        if (range > 0.0f)
        {
            std::vector<uint64> nearby;   // ("near" is a Windows macro)
            {
                std::lock_guard<std::mutex> l(g_lock);
                for (auto& zs : g_zones)
                    for (auto& kv : zs.second.alive)
                        if (kv.second.mapId == p->GetMapId() && kv.second.instanceId == instanceId)
                            nearby.push_back(kv.second.guid);
            }
            for (uint64 g : nearby)
                if (Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(g)))
                    if (c->IsAlive() && p->GetExactDist2d(c) <= range)
                        Arpg::Monsters::SendUniqueAlert(p, c, "superunique");
            // Classic Blizzard rares too (owner 2026-11-29 "drop NPC scan ... make sure our new addon can find the classic
            // Blizz rares"), every 2 s.
            bool scan = false;
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& last = g_lastRareScan[key];
                if (!last || getMSTimeDiff(last, now) >= 2000)
                {
                    last = now;
                    scan = true;
                }
            }
            if (scan)
            {
                Arpg::Monsters::ScanRaresNear(p);
                Arpg::Monsters::UpdateAlerts(p);
            }
        }

        // Abilities: one per tick for each Superunique fighting this player.
        std::vector<Live> fighting;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto& zs : g_zones)
                for (auto& kv : zs.second.alive)
                    fighting.push_back(kv.second);
        }
        for (Live const& lv : fighting)
        {
            Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(lv.guid));
            // Abilities go at whoever holds its aggro (the player, a bot tank in the party, a pet, a guard), as long as a real
            // player is near (no fights run in empty zones).
            Unit* target = c ? c->GetVictim() : nullptr;
            if (!c || !c->IsAlive() || !target || !target->IsAlive() || !c->IsWithinDistInMap(p, 100.0f) ||
                !c->IsWithinDistInMap(target, 40.0f))
                continue;
            // m19: the Lob on its own timer goes first (no cast bar; thrown by a helper, so the mob's own casts don't block it).
            if (Arpg::Monsters::LobTick(p, c))
                continue;
            // A cast in progress: ours (a ground skill's carrier, a kit ability) is never cut off. The mob's OWN cast (owner
            // 2026-12-05: a caster Superunique - Windfury Matriarch's Lightning Bolt - starved its whole kit) is interrupted
            // when one of our skills is due, so the kit always gets its turn.
            if (c->HasUnitState(UNIT_STATE_CASTING))
            {
                uint64 const key = c->GetGUID().GetRawValue();
                Spell const* cs = c->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                if (!cs)
                    cs = c->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                uint32 const castId = cs ? cs->GetSpellInfo()->Id : 0;
                Arpg::M9Settings const ms = sArpgConfig.Get().m9;
                bool own = Arpg::Monsters::MechanicActive(key) || castId == ms.mechCarrierInterrupt || castId == ms.mechCarrierSolid;
                bool abilityDue = false;
                for (size_t i = 0; i < lv.abilities.size(); ++i)
                {
                    own = own || lv.abilities[i].spell == castId;
                    if (!lv.lastUse[i] || getMSTimeDiff(lv.lastUse[i], now) >= lv.abilities[i].everyMs)
                        abilityDue = true;
                }
                if (own || !(abilityDue || Arpg::Monsters::MechanicDue(key)))
                    continue;
                c->InterruptNonMeleeSpells(false);
                Rec(p, "superunique interrupts own cast spell=" + std::to_string(castId));
            }
            // m13: a ground mechanic when one is due (always aimed at this real player); its cast blocks the skills.
            Arpg::Monsters::MechanicTick(p, c, lv.id);
            // Also between the end of the cast and the impact (2026-12-30: a spell started there swallowed the crossfire's next wave).
            if (c->HasUnitState(UNIT_STATE_CASTING) || Arpg::Monsters::MechanicActive(c->GetGUID().GetRawValue()))
                continue;
            for (size_t i = 0; i < lv.abilities.size(); ++i)
            {
                Ability const& a = lv.abilities[i];
                if (lv.lastUse[i] && getMSTimeDiff(lv.lastUse[i], now) < a.everyMs)
                    continue;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_byGuid.find(lv.guid);
                    if (it != g_byGuid.end())
                        g_zones[it->second.first].alive[it->second.second].lastUse[i] = now;
                }
                // Casts keep their cast time (interruptible); instants are fully triggered (no weapon/range checks).
                c->CastSpell(target, a.spell, a.kind == 0 ? TRIGGERED_FULL_MASK : TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
                Rec(p, "superunique ability spell=" + std::to_string(a.spell) + " kind=" + std::to_string(a.kind) + " casting=" +
                    (c->HasUnitState(UNIT_STATE_CASTING) ? "1" : "0") + " target=" + (target == p ? "me" :
                    target->GetTypeId() == TYPEID_PLAYER ? "player" : "creature"));
                break;
            }
        }
    }

    bool LiveOf(Unit* u, Live& out)
    {
        Creature* c = u ? u->ToCreature() : nullptr;
        if (!c)
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_byGuid.find(c->GetGUID().GetRawValue());
        if (it == g_byGuid.end())
            return false;
        out = g_zones[it->second.first].alive[it->second.second];
        return true;
    }

    class ArpgSuperuniqueUnitScript : public UnitScript
    {
    public:
        ArpgSuperuniqueUnitScript() : UnitScript("arpg_superuniques_unit") { }

        // Kit abilities hit for a % of the target's max health (the spell's own number is ignored).
        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
        {
            if (!spellInfo || !target)
                return;
            Live lv;
            if (!LiveOf(attacker, lv))
                return;
            for (Ability const& a : lv.abilities)
                if (a.spell == spellInfo->Id)
                {
                    uint32 base = Arpg::Core::AffixDamage(lv.band, target->GetMaxHealth());
                    damage = int32(std::min<uint64>(uint64(base) * a.damagePct / 100, target->GetMaxHealth() - 1));
                    if (Player* tp = target->ToPlayer())   // bots are players too: a party tank sees the same % hit
                        Rec(tp, "superunique hit spell=" + std::to_string(a.spell) + " dmg=" + std::to_string(damage));
                    return;
                }
        }
    };

    class ArpgSuperuniquePlayerScript : public PlayerScript
    {
    public:
        ArpgSuperuniquePlayerScript() : PlayerScript("arpg_superuniques") { }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (player->IsInWorld() && Arpg::Scaling::IsRealPlayer(player))
                Tick(player);
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_lastTick.erase(player->GetGUID().GetCounter());
        }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed)
                return;
            uint64 raw = killed->GetGUID().GetRawValue();
            Live lv;
            uint32 zone = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_byGuid.find(raw);
                if (it == g_byGuid.end())
                    return;
                zone = it->second.first;
                ZoneState& z = g_zones[zone];
                lv = z.alive[it->second.second];
                z.alive.erase(it->second.second);
                z.lastKilled = lv.id;
                if (lv.square)
                    FreeSquare(lv, true);
                else
                    z.respawnAt = getMSTime() + sArpgConfig.Get().superuniqueRespawnDelaySec * IN_MILLISECONDS;
                g_byGuid.erase(it);
                g_lastKilledBy[killer->GetGUID().GetCounter()] = raw;
            }
            Arpg::Scaling::Forget(raw);
            Arpg::Monsters::ForgetMechanics(raw);
            killed->setActive(false, ActiveFlags::Script);
            Arpg::Settings const& s = sArpgConfig.Get();
            // Health orb (40%).
            uint32 heal = Arpg::Core::OrbAmount(lv.band, killer->GetMaxHealth());
            killer->ModifyHealth(int32(heal));
            Powers pt = killer->GetPowerType();
            killer->ModifyPower(pt, int32(Arpg::Core::OrbAmount(lv.band, uint32(std::max(0, killer->GetMaxPower(pt))))));
            uint32 const baseEntry = Arpg::Monsters::BaseEntry(killed->GetEntry());
            // One player's share (m12-drop-tables, Arpg.Superunique.DropTable): one item from the level table - green, blue or
            // this Superunique's own Unique (on a base of its slot) - no bad-luck counter. The killer's share goes into the
            // corpse; with friends (m8) every other real player of the group nearby gets their own share.
            uint32 ownUnique = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto d = g_defs.find(lv.id);
                ownUnique = d != g_defs.end() ? d->second.uniqueId : 0;
            }
            // m24b / m33 (owner 2026-12-10, 2026-12-13): DropCount item rolls per share on green / blue / purple, each one an
            // item (a missing base falls back a quality); then one separate roll for a Unique (own, else a random one) and
            // Salvaged Essences scaled by level.
            std::vector<Arpg::Core::DropPoint> const forcedUnique = { Arpg::Core::DropPoint{ 1, 0.0, 0.0, 100.0, 0.0 } };
            Arpg::Core::SuHealthBonus const tough = Arpg::Core::SuHealthOf(s.superuniqueHealth, lv.healthStep);   // m57
            bool const finale = Arpg::Dungeons::IsGauntletFinale(killed);   // m83: the last opponent pays more
            auto share = [&](Player* p, bool intoCorpse)
            {
                std::string firstQuality, items, qualities, stats;
                Arpg::Core::RewardBonus boost = Arpg::Character::RewardOf(p);   // m39: quality / Unique chance
                boost.qualityShift += tough.qualityShift;
                boost.uniqueMult *= tough.uniqueMult;
                uint32 const rolls = s.superuniqueDropCount + uint32(Arpg::Core::ExtraItems(tough.itemPct, frand(0.0f, 100.0f)));
                uint32 firstItem = 0, dropped = 0;
                auto give = [&](uint32 item, uint32 count)
                {
                    if (intoCorpse)
                    {
                        Arpg::Monsters::AddLootItem(killed->loot, item, count);
                        killed->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
                    }
                    else
                        for (uint32 c = 0; c < count; ++c)
                            Arpg::Loot::AddPersonalItem(p, killed, item);
                };
                for (uint32 i = 0; i < rolls; ++i)
                {
                    std::string quality;
                    uint32 item = Arpg::Monsters::DropTableItem(p, killed, s.superuniqueDrops, ownUnique, quality, &boost);
                    if (!item)   // "make sure we get 3 items": nothing at that quality and level -> a green
                    {
                        item = Arpg::Monsters::FloorItem(p, ITEM_QUALITY_UNCOMMON);
                        quality = item ? "green" : "none";
                    }
                    if (i == 0)
                    {
                        firstQuality = quality;
                        firstItem = item;
                    }
                    qualities += (qualities.empty() ? "" : ",") + quality;
                    if (!item)
                        continue;
                    ++dropped;
                    items += (items.empty() ? "" : ",") + std::to_string(item);
                    // Main stat (3 Agility / 4 Strength / 5 Intellect, 0 none) for the spec-drop check (owner 2026-12-14).
                    uint32 mainStat = 0;
                    if (ItemTemplate const* t = sObjectMgr->GetItemTemplate(item))
                        for (uint8 k = 0; k < MAX_ITEM_PROTO_STATS && !mainStat; ++k)
                        {
                            uint32 const st = t->ItemStat[k].ItemStatType;
                            if ((st == ITEM_MOD_AGILITY || st == ITEM_MOD_STRENGTH || st == ITEM_MOD_INTELLECT) && t->ItemStat[k].ItemStatValue > 0)
                                mainStat = st;
                        }
                    stats += (stats.empty() ? "" : ",") + std::to_string(mainStat);
                    give(item, 1);
                }
                if (finale && s.m9.gauntletFinishPurple)
                    if (uint32 const purple = Arpg::Monsters::FloorItem(p, ITEM_QUALITY_EPIC))
                    {
                        give(purple, 1);
                        Rec(p, "gauntlet finale item=" + std::to_string(purple) + " quality=" +
                            std::to_string(sObjectMgr->GetItemTemplate(purple) ? sObjectMgr->GetItemTemplate(purple)->Quality : 0));
                    }
                // The Unique: its own roll (the pending Unique is one per player and kill).
                uint32 uniqueBase = 0;
                Arpg::Core::DropPoint uniqueRates = Arpg::Core::DropRatesAt(s.superuniqueUniques, int(p->GetLevel()));
                Arpg::Core::BoostRates(uniqueRates.green, uniqueRates.blue, uniqueRates.unique, 0.0f, boost.uniqueMult);
                bool unique = false;
                for (int i = 0; i <= (finale ? s.m9.gauntletFinishUniqueRolls : 0) && !unique; ++i)
                    unique = Arpg::Core::RollDropQuality(uniqueRates, rand_norm()) == Arpg::Core::DropQuality::Unique;
                if (unique)
                {
                    std::string quality;
                    uniqueBase = Arpg::Monsters::DropTableItem(p, killed, forcedUnique, ownUnique, quality);
                    if (quality != "unique")   // no base for its slot: DropTableItem gave a blue instead - keep it as a bonus
                        Rec(p, "superunique unique fallback quality=" + quality + " item=" + std::to_string(uniqueBase));
                    if (uniqueBase)
                        give(uniqueBase, 1);
                }
                // Essences.
                int const lvl = std::clamp(int(p->GetLevel()), 1, 90);
                uint32 const essences = uint32(std::lround(double(tough.essenceMult) * (double(s.superuniqueEssences1) +
                    (double(s.superuniqueEssences90) - double(s.superuniqueEssences1)) * double(lvl - 1) / 89.0)));
                if (essences)
                    give(Arpg::Monsters::SalvagedEssenceItem, essences);
                // One catalyst: Lesser / Greater / Grand by the level table (green / blue / unique columns).
                uint32 catalyst = 0;
                switch (Arpg::Core::RollDropQuality(Arpg::Core::DropRatesAt(s.superuniqueCatalysts, int(p->GetLevel())), rand_norm()))
                {
                    case Arpg::Core::DropQuality::Green: catalyst = 700001; break;    // Lesser Catalyst
                    case Arpg::Core::DropQuality::Blue: catalyst = 700002; break;     // Greater Catalyst
                    case Arpg::Core::DropQuality::Unique: catalyst = 700003; break;   // Grand Catalyst
                    default: break;
                }
                if (catalyst)
                    give(catalyst, 1);
                Rec(p, "superunique " + std::string(intoCorpse ? "killed" : "share") + " id=" + std::to_string(lv.id) + " entry=" +
                    std::to_string(baseEntry) + " tag=" + killed->GetName() + (intoCorpse ? " orb_health=" + std::to_string(heal) : "") +
                    " drop=" + firstQuality + " item=" + std::to_string(firstItem) + " drops=" + std::to_string(dropped) + " items=" + items +
                    " qualities=" + qualities + " stats=" + stats + " unique=" + (uniqueBase ? "1" : "0") + " unique_item=" + std::to_string(uniqueBase) +
                    " essences=" + std::to_string(essences) + " catalyst=" + std::to_string(catalyst) +
                    " health_step=" + std::to_string(lv.healthStep) + " unique_x100=" + std::to_string(int(std::lround(boost.uniqueMult * 100.0f))));
            };
            share(killer, true);
            for (Player* m : Arpg::Loot::PersonalRecipients(killer, killed))
                share(m, false);
        }
    };
}

namespace Arpg::Monsters
{
    bool IsSuperuniqueAbility(Unit* attacker, uint32 spell)
    {
        Live lv;
        if (!LiveOf(attacker, lv))
            return false;
        for (Ability const& a : lv.abilities)
            if (a.spell == spell)
                return true;
        return false;
    }

    bool IsLiveSuperunique(uint64 creatureGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        for (auto const& zs : g_zones)
            for (auto const& kv : zs.second.alive)
                if (kv.second.guid == creatureGuid)
                    return true;
        return false;
    }

    Creature* NearestSuperunique(Player* p, float range, uint32 baseEntry)
    {
        std::vector<uint64> guids;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& zs : g_zones)
                for (auto const& kv : zs.second.alive)
                    guids.push_back(kv.second.guid);
        }
        Creature* best = nullptr;
        float bestDist = range;
        for (uint64 g : guids)
            if (Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(g)))
                if (c->IsAlive() && c->GetMap() == p->GetMap() && p->GetDistance(c) < bestDist &&
                    (!baseEntry || BaseEntry(c->GetEntry()) == baseEntry))
                {
                    best = c;
                    bestDist = p->GetDistance(c);
                }
        return best;
    }

    Creature* MechanicSuperunique(Player* p, float range)
    {
        std::vector<uint64> guids;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& zs : g_zones)
                for (auto const& kv : zs.second.alive)
                    guids.push_back(kv.second.guid);
        }
        Creature* best = nullptr;
        float bestDist = range;
        for (uint64 g : guids)
            if (Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(g)))
                if (c->IsAlive() && c->GetMap() == p->GetMap() && p->GetDistance(c) < bestDist && Arpg::Monsters::MechanicActive(g))
                {
                    best = c;
                    bestDist = p->GetDistance(c);
                }
        return best ? best : NearestSuperunique(p, range);
    }

    std::string LoadSuperuniqueData()
    {
        std::unordered_map<uint32, Def> defs;
        std::unordered_map<uint32, std::vector<uint32>> pools;
        uint32 unfightable = 0;
        std::unordered_map<uint32, std::vector<Point>> points;
        std::unordered_map<uint32, std::vector<Ability>> kits;
        std::vector<Core::MonsterBand> bands;
        if (QueryResult r = WorldDatabase.Query("SELECT id, zone_id, creature_entry, kit_id, weight FROM arpg_superunique"))
            do
            {
                Field* f = r->Fetch();
                Def d{ f[0].GetUInt32(), f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetUInt32(), f[4].GetUInt32(), 0 };
                CreatureTemplate const* ct = sObjectMgr->GetCreatureTemplate(d.entry);
                if (!ct)
                    continue;
                // Never a creature one can't fight (owner 2026-11-30: an untargetable "Unique Ash'ari Crystal"): not selectable,
                // not attackable, immune to players, a trigger, or no real creature type (scenery / quest props).
                if ((ct->unit_flags & (UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC)) ||
                    (ct->flags_extra & CREATURE_FLAG_EXTRA_TRIGGER) || ct->type == CREATURE_TYPE_NOT_SPECIFIED ||
                    ct->type == CREATURE_TYPE_TOTEM || ct->type == CREATURE_TYPE_GAS_CLOUD)
                {
                    ++unfightable;
                    continue;
                }
                defs[d.id] = d;
                pools[d.zone].push_back(d.id);
            } while (r->NextRow());
        // Each Superunique's own Unique (arpg_superunique_unique); without a row it drops a random one.
        if (QueryResult r = WorldDatabase.Query("SELECT superunique_id, unique_id FROM arpg_superunique_unique"))
            do
            {
                Field* f = r->Fetch();
                auto it = defs.find(f[0].GetUInt32());
                if (it != defs.end())
                    it->second.uniqueId = f[1].GetUInt32();
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT superunique_id, map, x, y, z, o FROM arpg_superunique_spawn"))
            do
            {
                Field* f = r->Fetch();
                points[f[0].GetUInt32()].push_back({ f[1].GetUInt16(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat(), f[5].GetFloat() });
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT kit_id, spell_id, kind, every_ms, damage_pct, min_player_level FROM arpg_superunique_ability ORDER BY kit_id, slot"))
            do
            {
                Field* f = r->Fetch();
                kits[f[0].GetUInt32()].push_back({ f[1].GetUInt32(), f[2].GetUInt8(), f[3].GetUInt32(), f[4].GetUInt16(), f[5].GetUInt8() });
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT kind, min_player_level, level_offset, health_mult, damage_mult, affix_min, affix_max, "
            "minions_min, minions_max, orb_pct, affix_damage_pct FROM arpg_monster_band WHERE kind = 1"))
            do
            {
                Field* f = r->Fetch();
                Core::MonsterBand b;
                b.kind = Core::MonsterKind(f[0].GetUInt8());
                b.minPlayerLevel = f[1].GetUInt8();
                b.levelOffset = f[2].GetInt8();
                b.healthMult = f[3].GetFloat();
                b.damageMult = f[4].GetFloat();
                b.affixMin = f[5].GetUInt8();
                b.affixMax = f[6].GetUInt8();
                b.minionsMin = f[7].GetUInt8();
                b.minionsMax = f[8].GetUInt8();
                b.orbPct = f[9].GetUInt8();
                b.affixDamagePct = f[10].GetUInt8();
                bands.push_back(b);
            } while (r->NextRow());
        std::unordered_set<uint32> offGround;
        if (QueryResult r = WorldDatabase.Query("SELECT CreatureId FROM creature_template_movement WHERE Ground = 0 OR Flight > 0"))
            do
                offGround.insert(r->Fetch()[0].GetUInt32());
            while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_offGround = offGround;
        g_defs = defs;
        g_pools = pools;
        g_points = points;
        g_kits = kits;
        g_bands = bands;
        return std::to_string(defs.size()) + " superuniques in " + std::to_string(pools.size()) + " zones (" +
            std::to_string(unfightable) + " unfightable skipped)";
    }

    // m34 kill XP (owner 2026-12-16): Superuniques give Arpg.Superunique.XpMult x and Champions Arpg.Champion.XpMult x the
    // core's kill XP. The core rewards the kill before OnCreatureKill, so the creature is still a live Superunique /
    // Champion here. Paragon XP and XP affixes build on this number.
    class ArpgKillXpFormulaScript : public FormulaScript
    {
    public:
        ArpgKillXpFormulaScript() : FormulaScript("arpg_kill_xp") { }

        // m65 (owner 2026-12-27: a Superunique in Eastern Plaguelands at 64 gave little XP): see Core/MonsterBands.h.
        void OnBaseGainCalculation(uint32& gain, uint8 playerLevel, uint8 mobLevel, ContentLevels content) override
        {
            if (sArpgConfig.Get().scaleXpByLevel)
                gain = Arpg::Core::KillXpForLevel(gain, playerLevel, mobLevel, int(content));
        }

        void OnGainCalculation(uint32& gain, Player* player, Unit* unit) override
        {
            Creature* c = unit ? unit->ToCreature() : nullptr;
            if (!gain || !c || !player)
                return;
            Arpg::Settings const& s = sArpgConfig.Get();
            // m35-difficulty (BALANCE §17): with a personal difficulty, a monster above the player pays its base-health ratio
            // instead of the core's +5 %/level, x (1 + XpPremiumPct % x difficulty); at the max level the chosen tier adds
            // TierXpPct % per tier (Paragon XP builds on this).
            if (Arpg::Scaling::IsRealPlayer(player))
            {
                Arpg::Character::DifficultyPick d = Arpg::Character::DifficultyOf(player);
                d.difficulty = Arpg::Character::RewardDifficulty(player);   // m39: in a 5-man the dungeon slider, raids 0
                int const diff = int(c->GetLevel()) - int(player->GetLevel());
                float dm = 1.0f, ratio = 1.0f;
                if (d.difficulty > 0 && diff > 0)
                {
                    CreatureTemplate const* t = c->GetCreatureTemplate();
                    CreatureBaseStats const* at = sObjectMgr->GetCreatureBaseStats(c->GetLevel(), t->unit_class);
                    CreatureBaseStats const* own = sObjectMgr->GetCreatureBaseStats(player->GetLevel(), t->unit_class);
                    uint32 const hpAt = at ? at->GenerateHealth(t) : 0, hpOwn = own ? own->GenerateHealth(t) : 0;
                    if (hpAt && hpOwn)
                        ratio = float(hpAt) / float(hpOwn);
                    dm = Arpg::Core::DifficultyXpMult(ratio, diff, d.difficulty, s.difficultyXpPremiumPct);
                }
                float const tm = Arpg::Core::TierMult(d.tier, s.difficultyTierXpPct);
                if (dm != 1.0f || tm != 1.0f)
                {
                    uint32 const before = gain;
                    gain = Arpg::Core::KillXpWithMult(Arpg::Core::KillXpWithMult(gain, dm), tm);
                    if (Arpg::TestEvents::Enabled())
                    {
                        char buf[160];
                        snprintf(buf, sizeof(buf), "kill_xp_difficulty difficulty=%d diff=%d ratio=%.3f mult=%.3f tier=%d base=%u xp=%u",
                            d.difficulty, diff, ratio, dm * tm, d.tier, before, gain);
                        Rec(player, buf);
                    }
                }
            }
            char const* kind = nullptr;
            float mult = 1.0f;
            int suStep = -1;   // its health step; -1 = no Superunique
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_byGuid.find(c->GetGUID().GetRawValue());
                if (it != g_byGuid.end())
                    suStep = g_zones[it->second.first].alive[it->second.second].healthStep;
            }
            if (suStep >= 0)
                kind = "superunique", mult = s.superuniqueXpMult * Arpg::Core::SuHealthOf(s.superuniqueHealth, suStep).xpMult;
            else if (IsChampion(c))
                kind = "champion", mult = s.championXpMult * ChampionModeXpMult(c);
            else
                return;
            uint32 const base = gain;
            gain = Arpg::Core::KillXpWithMult(gain, mult);
            if (Arpg::TestEvents::Enabled())
            {
                char buf[128];
                snprintf(buf, sizeof(buf), "kill_xp kind=%s mult=%.2f base=%u xp=%u", kind, mult, base, gain);
                Rec(player, buf);
            }
        }
    };

    void InstallSuperuniques()
    {
        new ArpgSuperuniquePlayerScript();
        new ArpgSuperuniqueUnitScript();
        new ArpgKillXpFormulaScript();
    }

    bool SpawnSuperuniqueNear(Player* player, uint32 id, std::string& out)
    {
        uint32 zone = player->GetZoneId();
        std::vector<uint64> old;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (!g_pools.count(zone)) { out = "no superunique pool for zone " + std::to_string(zone); return false; }
            if (id && (!g_defs.count(id) || g_defs[id].zone != zone)) { out = "superunique " + std::to_string(id) + " is not in zone " + std::to_string(zone); return false; }
            for (auto const& kv : g_zones[zone].alive)
                if (!kv.second.square)
                    old.push_back(kv.second.guid);
        }
        for (uint64 g : old)
        {
            Despawn(player, g);
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_byGuid.find(g);
            if (it != g_byGuid.end())
            {
                g_zones[zone].alive.erase(it->second.second);
                g_byGuid.erase(it);
            }
        }
        if (!id)
            id = PickNext(zone);
        Position pos = player->GetNearPosition(5.0f, 0.0f);
        return Spawn(player, zone, id, pos, out);
    }

    std::vector<uint32> GauntletLineUp(int level, int count, std::vector<uint32> const& without)
    {
        std::vector<Arpg::Core::GauntletCandidate> all;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& kv : g_defs)
                if (kv.second.weight && !g_offGround.count(kv.second.entry) && std::find(without.begin(), without.end(), kv.first) == without.end())
                    all.push_back({ kv.first, kv.second.entry, int(kv.second.zone), 0 });
        }
        std::vector<Arpg::Core::GauntletCandidate> fit;
        for (Arpg::Core::GauntletCandidate& c : all)
        {
            Arpg::Core::ZoneLevels const z = Arpg::Loot::ZoneLevelsFor(uint32(c.minLevel), 0);
            if (z.minLevel <= 0)
                continue;   // a zone without known levels
            c.minLevel = z.minLevel;
            c.maxLevel = z.maxLevel;
            fit.push_back(c);
        }
        return Arpg::Core::GauntletOpponents(fit, level, sArpgConfig.Get().m9.gauntletLevelRange, count, &Rand);
    }

    Creature* SpawnGauntletOpponent(Player* player, uint32 id, Position const& pos, std::string& out)
    {
        Creature* c = nullptr;
        return Spawn(player, ZoneKey(player->GetInstanceId()), id, pos, out, 0, 0, &c) ? c : nullptr;
    }

    uint32 SuperuniqueZone(uint32 id)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto const it = g_defs.find(id);
        return it == g_defs.end() ? 0 : it->second.zone;
    }

    void ForgetInstance(uint32 instanceId)
    {
        std::vector<uint64> gone;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto const z = g_zones.find(ZoneKey(instanceId));
            if (z == g_zones.end())
                return;
            for (auto const& kv : z->second.alive)
            {
                gone.push_back(kv.second.guid);
                g_byGuid.erase(kv.second.guid);
            }
            g_zones.erase(z);
        }
        for (uint64 g : gone)
            Arpg::Scaling::Forget(g);
    }

    float SpotDryRadius(Map* map, Position const& pos, float want) { return DryRadius(map, pos, want); }

    std::string DescribeDrySpots(Player* player)
    {
        uint32 const zone = player->GetZoneId();
        Map* map = player->GetMap();
        std::vector<uint32> pool;
        int points = 0, wet = 0, placed = 0, bad = 0;
        std::vector<Point> all;
        {
            std::lock_guard<std::mutex> l(g_lock);
            pool = g_pools[zone];
            for (uint32 id : pool)
                for (Point const& pt : g_points[id])
                    if (pt.map == map->GetId())
                        all.push_back(pt);
        }
        float const want = std::max(1.0f, sArpgConfig.Get().m9.suWaterDistance);
        for (Point const& pt : all)
        {
            Position pos;
            pos.Relocate(pt.x, pt.y, pt.z, pt.o);
            ++points;
            wet += DryRadius(map, pos, 10.0f) < 10.0f;
        }
        uint32 const t0 = getMSTime();
        for (uint32 id : pool)
            for (int i = 0; i < 10; ++i)
            {
                Position pos;
                if (!RandomPoint(id, map, pos))
                    continue;
                ++placed;
                bad += DryRadius(map, pos, 10.0f) < 10.0f;
            }
        return "zone=" + std::to_string(zone) + " want=" + std::to_string(int(want)) + " points=" + std::to_string(points) + " wet=" + std::to_string(wet) +
            " tried=" + std::to_string(pool.size() * 10) + " placed=" + std::to_string(placed) + " placed_wet=" + std::to_string(bad) + " ms=" +
            std::to_string(getMSTimeDiff(t0, getMSTime()));
    }

    void SkipSuperuniqueDelay(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_zones[player->GetZoneId()].respawnAt = 0;
        for (auto& kv : g_squares)
            if (!kv.second.slot)
                kv.second.readyAtS = 0;
    }

    Creature* ZoneSuperunique(Player* player)
    {
        uint64 guid = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto z = g_zones.find(ZoneKeyOf(player));
            if (z == g_zones.end() || z->second.alive.empty())
                return nullptr;
            guid = z->second.alive.begin()->second.guid;
        }
        return ObjectAccessor::GetCreature(*player, ObjectGuid(guid));
    }

    Creature* LastKilledSuperunique(Player* player)
    {
        uint64 guid = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_lastKilledBy.find(player->GetGUID().GetCounter());
            if (it == g_lastKilledBy.end())
                return nullptr;
            guid = it->second;
        }
        return ObjectAccessor::GetCreature(*player, ObjectGuid(guid));
    }

    bool IsNativeSuperuniqueRare(Creature* c)
    {
        if (!c || c->IsSummon() || !sArpgConfig.Get().superuniqueEnabled)
            return false;
        // Only real rares step aside: a pool can also hold a zone's ordinary monster (zones without rares, m9-champion-camps),
        // and its normal copies must stay.
        CreatureTemplate const* t = c->GetCreatureTemplate();
        if (!t || (t->rank != CREATURE_ELITE_RARE && t->rank != CREATURE_ELITE_RAREELITE))
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        if (g_byGuid.count(c->GetGUID().GetRawValue()))
            return false;
        for (auto const& kv : g_defs)
            if (kv.second.entry == c->GetEntry())
                return true;
        return false;
    }

    void ScanRaresNear(Player* player)
    {
        float range = 0.0f, leave = 0.0f;
        if (player)
            GetAlertRanges(player, range, leave);
        if (!player || range <= 0.0f || !player->IsInWorld())
            return;
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(player, range);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(player, units, check);
        Cell::VisitAllObjects(player, searcher, range);
        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            if (!c)
                continue;
            // Champions (their "Champion <name>" copy has the rare portrait): their own kind, so ArpgUI can filter them
            // (owner 2026-11-29 "track champions in the queue, but not get notified").
            bool const champion = Arpg::Monsters::IsChampion(c);
            CreatureTemplate const* t = c->GetCreatureTemplate();
            if (!t || (!champion && t->rank != CREATURE_ELITE_RARE && t->rank != CREATURE_ELITE_RAREELITE))
                continue;
            {
                std::lock_guard<std::mutex> l(g_lock);
                if (g_byGuid.count(c->GetGUID().GetRawValue()))
                    continue;   // one of ours: announced as a Superunique
            }
            if (!c->IsAlive() || player->GetExactDist2d(c) > range)
                continue;       // dead ones are dropped by UpdateAlerts (their next life is announced again)
            {
            }
            if (!champion && Arpg::Monsters::IsNativeSuperuniqueRare(c))
                continue;       // replaced by its Unique version on sight
            SendUniqueAlert(player, c, champion ? "champion" : "rare");
        }
    }

    void SetAlertRanges(Player* player, float alert, float leave)
    {
        if (!player)
            return;
        std::lock_guard<std::mutex> l(g_lock);
        if (alert <= 0.0f && leave <= 0.0f)
            g_alertRanges.erase(player->GetGUID().GetCounter());
        else
            g_alertRanges[player->GetGUID().GetCounter()] = { std::clamp(alert, 20.0f, 500.0f), std::clamp(leave, 50.0f, 2000.0f) };
    }

    void GetAlertRanges(Player* player, float& alert, float& leave)
    {
        M9Settings const& m = sArpgConfig.Get().m9;
        alert = m.uniqueAlertRange;
        leave = m.uniqueLeaveRange;
        if (alert <= 0.0f)
            return;     // switched off on the server
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_alertRanges.find(player->GetGUID().GetCounter());
        if (it != g_alertRanges.end())
        {
            alert = it->second.first;
            leave = it->second.second;
        }
        leave = std::max(leave, alert + 10.0f);
    }

    void UpdateAlerts(Player* player)
    {
        if (!player || !player->GetSession())
            return;
        float alert = 0.0f, leave = 0.0f;
        GetAlertRanges(player, alert, leave);
        std::vector<std::pair<uint64, Announced>> list;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_alerted.find(player->GetGUID().GetCounter());
            if (it == g_alerted.end())
                return;
            list.assign(it->second.begin(), it->second.end());
        }
        for (auto const& kv : list)
        {
            Creature* c = ObjectAccessor::GetCreature(*player, ObjectGuid(kv.first));
            bool const gone = !c || !c->IsAlive() || c->GetMapId() != player->GetMapId();
            if (!gone && player->GetExactDist2d(c) <= leave)
                continue;
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_alerted[player->GetGUID().GetCounter()].erase(kv.first);
            }
            char buf[96];
            snprintf(buf, sizeof(buf), "ARPGX|%s|%llu", kv.second.kind.c_str(), (unsigned long long)kv.second.counter);
            ChatHandler(player->GetSession()).SendSysMessage(buf);
            Rec(player, std::string("unique alert removed kind=") + kv.second.kind + (gone ? " gone" : " far"));
        }
    }

    void SendUniqueAlert(Player* player, Creature* creature, char const* kind)
    {
        if (!player || !creature || !player->GetSession() || !Arpg::Scaling::IsRealPlayer(player))
            return;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto& seen = g_alerted[player->GetGUID().GetCounter()];
            if (seen.size() > 2000)
                seen.clear();
            if (!seen.emplace(creature->GetGUID().GetRawValue(), Announced{ kind, creature->GetGUID().GetCounter() }).second)
                return;
        }
        float x = creature->GetPositionX(), y = creature->GetPositionY();
        uint32 const zone = creature->GetZoneId();
        sDBCManager.Map2ZoneCoordinates(x, y, zone);
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(creature->GetAreaId());
        std::string name = creature->GetName();
        std::replace(name.begin(), name.end(), '|', '/');
        char buf[256];
        // Then the creature's id (ArpgUI dismisses one monster for good; its respawn keeps the id) and its ZONE: x/y are on that
        // zone's map, which is not always the player's (a square Superunique across a zone border put the TomTom arrow
        // 1600 yd off - owner 2026-11-29).
        snprintf(buf, sizeof(buf), "ARPGU|%s|%s|%.1f|%.1f|%d|%s|%llu|%u", kind, name.c_str(), x, y, int(player->GetExactDist2d(creature)),
            area ? area->area_name : "", (unsigned long long)creature->GetGUID().GetCounter(), zone);
        ChatHandler(player->GetSession()).SendSysMessage(buf);
        Rec(player, std::string("unique alert kind=") + kind + " name=" + name + " dist=" + std::to_string(int(player->GetExactDist2d(creature))));
    }

    std::string DescribeSuperuniques(Player* player)
    {
        uint32 zone = player->GetZoneId();
        std::lock_guard<std::mutex> l(g_lock);
        auto pool = g_pools.find(zone);
        ZoneState& z = g_zones[zone];
        uint32 now = getMSTime();
        std::string out = "superunique zone=" + std::to_string(zone) + " pool=" + std::to_string(pool == g_pools.end() ? 0 : pool->second.size()) +
            " alive=" + std::to_string(z.alive.size());
        for (auto const& kv : z.alive)
        {
            out += std::string(" [") + (kv.second.square ? "square " : "") + "id=" + std::to_string(kv.second.id) + " entry=" +
                std::to_string(g_defs[kv.second.id].entry) + " abilities=" +
                std::to_string(kv.second.abilities.size());
            if (Creature* c = ObjectAccessor::GetCreature(*player, ObjectGuid(kv.second.guid)))
                out += " level=" + std::to_string(c->GetLevel()) + " hp=" + std::to_string(c->GetMaxHealth()) + " dist=" +
                    std::to_string(int(player->GetDistance(c))) + " combat=" + (c->IsInCombat() ? "1" : "0") + " victim=" +
                    (c->GetVictim() ? (c->GetVictim() == player ? "me" : "other") : "none") + " casting=" +
                    (c->HasUnitState(UNIT_STATE_CASTING) ? "1" : "0") + " ai=" + c->GetAIName();
            out += "]";
        }
        int32 left = z.respawnAt ? int32(z.respawnAt - now) : 0;
        out += " respawn_in=" + std::to_string(std::max(0, left / 1000)) + " last_killed=" + std::to_string(z.lastKilled);
        if (float size = sArpgConfig.Get().m9.suSquareSize; size > 0.0f)
        {
            SquareState const& sq = g_squares[Arpg::Core::CampKey(player->GetMapId(), player->GetPositionX(), player->GetPositionY(), size)];
            uint32 const nowS = uint32(GameTime::GetGameTime());
            out += " square live=" + std::to_string(sq.slot ? 1 : 0) + " wait=" + std::to_string(sq.readyAtS > nowS ? sq.readyAtS - nowS : 0);
        }
        return out;
    }
}
