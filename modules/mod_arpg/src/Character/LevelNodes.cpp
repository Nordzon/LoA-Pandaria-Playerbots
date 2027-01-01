#include "Character/LevelNodes.h"

#include "ArpgConfig.h"
#include "Core/Gathering.h"
#include "Core/LootSubstitution.h"
#include "Loot/ZoneLevels.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "LootMgr.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Timer.h"

#include <algorithm>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    float const NearRange = 150.0f;     // farther than a player sees nodes, so they change out of sight
    uint32 const TickMs = 2000;

    struct Node { uint32 entry = 0; int kind = 0; int level = 0; int weight = 0; };   // kind 1 = herb, 2 = ore
    struct Material { int kind = 0; int level = 0; };                                  // kind 1 = leather, 2 = cloth

    struct Tables
    {
        std::unordered_map<uint32, Node> nodes;                    // every node that may be replaced
        std::map<int, std::map<int, std::vector<Node>>> choices;   // kind -> tier level -> what comes instead
        std::unordered_map<uint32, Material> materials;
        std::map<int, std::map<int, uint32>> targets;              // kind -> tier level -> item
    };

    // Swapped whole on reload (grid loads and ticks read it from map threads).
    std::mutex g_lock;
    std::shared_ptr<Tables const> g_tables = std::make_shared<Tables>();
    std::unordered_map<uint32, uint32> g_lastTick;   // player guid -> getMSTime

    std::shared_ptr<Tables const> Get()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_tables;
    }

    template <class T>
    std::vector<int> Keys(std::map<int, T> const& m)
    {
        std::vector<int> out;
        for (auto const& kv : m)
            out.push_back(kv.first);
        return out;
    }

    // The node this spot has for the real players near; `original` = nothing to change.
    uint32 Desired(Tables const& t, Map* map, uint32 spawnId, uint32 original, uint32 phaseMask, float x, float y, float z)
    {
        auto const it = t.nodes.find(original);
        if (it == t.nodes.end() || !map || map->Instanceable())
            return original;
        // Owner 2026-12-27: "when more people are nearby, just drop the highest level nodes".
        int highest = 0;
        bool const questNode = sObjectMgr->IsGameObjectForQuests(original);
        GameObjectTemplate const* info = questNode ? sObjectMgr->GetGameObjectTemplate(original) : nullptr;
        for (auto const& ref : map->GetPlayers())
        {
            Player* p = ref.GetSource();
            if (!p || !p->IsInWorld() || !Arpg::Scaling::IsRealPlayer(p) || p->GetExactDist(x, y, z) > NearRange)
                continue;
            if (info && LootTemplates_Gameobject.HaveQuestLootForPlayer(info->GetLootId(), p))
                return original;   // somebody's quest needs this one
            highest = std::max(highest, int(p->GetLevel()));
        }
        if (!highest)
            return original;
        Arpg::Settings const s = sArpgConfig.Get();
        if (!s.m9.nodesLevelUp || !s.scale.enabled)
            return original;
        uint32 zone = 0, area = 0;
        map->GetZoneAndAreaId(phaseMask, zone, area, x, y, z);
        Arpg::Core::ZoneLevels const levels = Arpg::Loot::ZoneLevelsFor(zone, area);
        if (levels.maxLevel <= 0 || highest <= levels.maxLevel)
            return original;   // unknown, uncapped or at its own level
        if (int(Arpg::Core::SpawnRoll(spawnId, 1) % 100) < s.m9.nodesKeepPct)
            return original;
        auto const kind = t.choices.find(it->second.kind);
        if (kind == t.choices.end())
            return original;
        int const tier = Arpg::Core::TierFor(Keys(kind->second), Arpg::Core::LootLevel(highest, levels, s.scaleZoneCapAbove, false));
        if (tier <= it->second.level)
            return original;
        std::vector<Node> const& list = kind->second.at(tier);
        std::vector<int> weights;
        for (Node const& n : list)
            weights.push_back(n.weight);
        int const pick = Arpg::Core::WeightedPick(weights, Arpg::Core::SpawnRoll(spawnId, 2));
        return pick < 0 ? original : list[size_t(pick)].entry;
    }

    uint32 SpawnEntryHook(Map* map, uint32 spawnId, uint32 entry, uint32 phaseMask, float x, float y, float z)
    {
        return Desired(*Get(), map, spawnId, entry, phaseMask, x, y, z);
    }

    // Herb and ore spawns near: only those whose spawn data is in the table (summoned ones are left alone).
    std::list<GameObject*> NodesNear(Tables const& t, Player* player, float radius)
    {
        std::list<GameObject*> out;
        auto check = [&t, player, radius](GameObject* go)
        {
            GameObjectData const* d = go->GetGOData();
            return d && t.nodes.count(d->id) && go->IsWithinDist(player, radius, false);
        };
        Trinity::GameObjectListSearcher<decltype(check)> searcher(player, out, check);
        Cell::VisitAllObjects(player, searcher, radius);
        return out;
    }

    uint32 DesiredFor(Tables const& t, GameObject* go)
    {
        return Desired(t, go->GetMap(), go->GetDBTableGUIDLow(), go->GetGOData()->id, go->GetPhaseMask(),
            go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
    }

    void Tick(Player* player)
    {
        Map* map = player->GetMap();
        // A gathering cast in progress keeps its node.
        if (!map || map->Instanceable() || player->IsNonMeleeSpellCasted(false))
            return;
        std::shared_ptr<Tables const> const t = Get();
        for (GameObject* go : NodesNear(*t, player, NearRange))
        {
            if (go->getLootState() != GO_READY || !go->loot.empty())
                continue;   // somebody is at it
            uint32 const want = DesiredFor(*t, go);
            if (want == go->GetEntry())
                continue;
            if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(want))
            {
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "node spawn=" + std::to_string(go->GetDBTableGUIDLow()) +
                    " from=" + std::to_string(go->GetEntry()) + " to=" + std::to_string(want));
                go->ArpgSetTemplate(info);
            }
        }
    }

    class ArpgLevelNodesPlayerScript : public PlayerScript
    {
    public:
        ArpgLevelNodesPlayerScript() : PlayerScript("arpg_level_nodes") { }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (!player->IsInWorld() || !Arpg::Scaling::IsRealPlayer(player))
                return;
            uint32 const now = getMSTime();
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& last = g_lastTick[player->GetGUID().GetCounter()];
                if (last && getMSTimeDiff(last, now) < TickMs)
                    return;
                last = now ? now : 1;
            }
            Tick(player);
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_lastTick.erase(player->GetGUID().GetCounter());
        }
    };
}

namespace Arpg::Character
{
    void InstallLevelNodes()
    {
        ArpgHooks::GoSpawnEntry = &SpawnEntryHook;
        new ArpgLevelNodesPlayerScript();
    }

    uint32 NodeForLevel(int kind, int level, uint32 roll)
    {
        std::shared_ptr<Tables const> const t = Get();
        auto const it = t->choices.find(kind);
        if (it == t->choices.end())
            return 0;
        auto const tier = it->second.find(Arpg::Core::TierFor(Keys(it->second), level));
        if (tier == it->second.end())
            return 0;
        std::vector<int> weights;
        for (Node const& n : tier->second)
            weights.push_back(n.weight);
        int const pick = Arpg::Core::WeightedPick(weights, roll);
        return pick < 0 ? 0 : tier->second[size_t(pick)].entry;
    }

    std::string LoadLevelNodes()
    {
        auto t = std::make_shared<Tables>();
        size_t bad = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT entry, kind, min_level, weight FROM arpg_level_node"))
            do
            {
                Field* f = r->Fetch();
                Node n;
                n.entry = f[0].GetUInt32();
                n.kind = int(f[1].GetUInt8());
                n.level = int(f[2].GetUInt8());
                n.weight = int(f[3].GetUInt16());
                GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(n.entry);
                if (!info || info->type != GAMEOBJECT_TYPE_CHEST || !LootTemplates_Gameobject.HaveLootFor(info->GetLootId()))
                {
                    ++bad;
                    continue;
                }
                t->nodes[n.entry] = n;
                if (n.weight > 0)
                    t->choices[n.kind][n.level].push_back(n);
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT item_id, kind, min_level, is_target FROM arpg_level_material"))
            do
            {
                Field* f = r->Fetch();
                uint32 const item = f[0].GetUInt32();
                Material const m{ int(f[1].GetUInt8()), int(f[2].GetUInt8()) };
                if (!sObjectMgr->GetItemTemplate(item))
                {
                    ++bad;
                    continue;
                }
                t->materials[item] = m;
                if (f[3].GetUInt8())
                    t->targets[m.kind][m.level] = item;
            } while (r->NextRow());
        std::string const out = "level nodes=" + std::to_string(t->nodes.size()) + " materials=" + std::to_string(t->materials.size()) +
            " bad=" + std::to_string(bad);
        std::lock_guard<std::mutex> l(g_lock);
        g_tables = std::move(t);
        return out;
    }

    void LevelMaterials(::Loot* loot, Player* owner, Creature* c, int level)
    {
        if (!loot || !owner || !c || !Arpg::Scaling::IsRealPlayer(owner) || !c->GetMap() || c->GetMap()->Instanceable())
            return;
        if (level <= int(c->GetCreatureTemplate()->maxlevel))
            return;   // not scaled up
        M9Settings const s = sArpgConfig.Get().m9;
        if (!s.materialsLevelUp || int(urand(0, 99)) < s.nodesKeepPct)
            return;
        std::shared_ptr<Tables const> const t = Get();
        for (LootItem& li : loot->items)
        {
            if (li.type != 0 || li.needs_quest)
                continue;
            auto const it = t->materials.find(li.itemid);
            if (it == t->materials.end())
                continue;
            auto const kind = t->targets.find(it->second.kind);
            if (kind == t->targets.end())
                continue;
            int const tier = Arpg::Core::TierFor(Keys(kind->second), level);
            if (tier <= it->second.level)
                continue;
            uint32 const to = kind->second.at(tier);
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "level material from=" + std::to_string(li.itemid) + " to=" +
                std::to_string(to) + " level=" + std::to_string(level));
            li.itemid = to;
        }
    }

    std::string DescribeLevelNodes(Player* player, float radius)
    {
        std::shared_ptr<Tables const> const t = Get();
        int total = 0, changed = 0, pending = 0;
        std::map<std::string, int> names;
        for (GameObject* go : NodesNear(*t, player, radius))
        {
            ++total;
            changed += go->GetEntry() != go->GetGOData()->id ? 1 : 0;
            pending += DesiredFor(*t, go) != go->GetEntry() ? 1 : 0;
            ++names[go->GetGOInfo()->name];
        }
        std::string out = "nodes=" + std::to_string(total) + " changed=" + std::to_string(changed) + " pending=" + std::to_string(pending) +
            " zone=" + std::to_string(player->GetZoneId());
        for (auto const& kv : names)
            out += ", " + std::to_string(kv.second) + " " + kv.first;
        return out;
    }

    std::string LevelNodeLoot(Player* player)
    {
        std::shared_ptr<Tables const> const t = Get();
        GameObject* best = nullptr;
        for (GameObject* go : NodesNear(*t, player, NearRange))
            if (go->GetEntry() != go->GetGOData()->id && (!best || player->GetDistance(go) < player->GetDistance(best)))
                best = go;
        if (!best)
            return "no changed node near";
        ::Loot loot;
        loot.FillLoot(best, best->GetGOInfo()->GetLootId(), LootTemplates_Gameobject, player, true);
        LockEntry const* lock = sLockStore.LookupEntry(best->GetGOInfo()->GetLockId());
        std::string out = best->GetGOInfo()->name + " entry=" + std::to_string(best->GetEntry()) + " was=" + std::to_string(best->GetGOData()->id) +
            " skill=" + std::to_string(lock ? lock->Skill[0] : 0) + " items=";
        for (LootItem const& li : loot.items)
            out += std::to_string(li.itemid) + "x" + std::to_string(li.count) + " ";
        return out;
    }

    std::string LevelMaterialTest(Player* player, uint32 itemId)
    {
        Creature* c = Arpg::Scaling::FindNearestScaled(player, 150.0f, false);
        if (!c)
            return "no scaled monster near";
        ::Loot loot;
        LootItem li;
        li.itemid = itemId;
        li.count = 1;
        loot.items.push_back(li);
        LevelMaterials(&loot, player, c, int(c->GetLevel()));
        return "material monster_level=" + std::to_string(c->GetLevel()) + " " + std::to_string(itemId) + "->" + std::to_string(loot.items[0].itemid);
    }
}
