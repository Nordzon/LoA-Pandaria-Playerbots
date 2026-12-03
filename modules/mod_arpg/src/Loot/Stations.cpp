#include "Loot/Stations.h"

#include "ArpgConfig.h"
#include "Loot/GiveItem.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "CellImpl.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <mutex>
#include <sstream>
#include <unordered_map>

namespace
{
    struct StationDef
    {
        uint32 id = 0;
        std::string name;
        uint32 goEntry = 0;
        uint32 focus = 0;              // SpellFocusObject.dbc id (gameobject_template.Data0 of goEntry)
        std::vector<uint32> skills;    // professions that use it; empty = everyone
    };

    std::mutex g_lock;
    std::vector<StationDef> g_defs;
    std::vector<std::pair<uint32, uint32>> g_tools;                              // (skill, item)
    std::unordered_map<uint64, std::map<uint32, ObjectGuid>> g_placed;           // player guid -> station id -> object

    std::vector<StationDef> Defs()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_defs;
    }

    void Rec(Player* p, std::string const& what) { Arpg::TestEvents::Record(p->GetGUID().GetCounter(), what); }

    bool Uses(Player* player, StationDef const& d)
    {
        if (d.skills.empty())
            return true;
        for (uint32 s : d.skills)
            if (player->HasSkill(s))
                return true;
        return false;
    }

    GameObject* Placed(Player* player, uint32 id)
    {
        ObjectGuid guid;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_placed.find(player->GetGUID().GetCounter());
            if (it == g_placed.end())
                return nullptr;
            auto s = it->second.find(id);
            if (s == it->second.end())
                return nullptr;
            guid = s->second;
        }
        GameObject* go = player->IsInWorld() ? player->GetMap()->GetGameObject(guid) : nullptr;
        return (go && go->isSpawned()) ? go : nullptr;
    }

    void Remove(GameObject* go)
    {
        if (!go)
            return;
        go->SetRespawnTime(0);
        go->Delete();
    }

    // A craft that needs a spell focus keeps the player's matching stations up for another idle period.
    class ArpgStationPlayerScript : public PlayerScript
    {
    public:
        ArpgStationPlayerScript() : PlayerScript("arpg_stations") { }

        void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
        {
            if (!player || !spell || !spell->GetSpellInfo() || !spell->GetSpellInfo()->RequiresSpellFocus)
                return;
            uint32 const focus = spell->GetSpellInfo()->RequiresSpellFocus;
            uint32 const idle = sArpgConfig.Get().m9.stationIdleS;
            for (StationDef const& d : Defs())
                if (d.focus == focus)
                    if (GameObject* go = Placed(player, d.id))
                        go->SetRespawnTime(int32(idle));
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_placed.erase(player->GetGUID().GetCounter());
        }
    };
}

namespace Arpg::Loot
{
    std::string LoadStations()
    {
        std::vector<StationDef> defs;
        std::vector<std::pair<uint32, uint32>> tools;
        if (QueryResult r = WorldDatabase.Query("SELECT s.id, s.name, s.go_entry, s.skills, t.Data0 FROM arpg_station s "
            "JOIN gameobject_template t ON t.entry = s.go_entry AND t.type = 8 ORDER BY s.sort, s.id"))
            do
            {
                Field* f = r->Fetch();
                StationDef d;
                d.id = f[0].GetUInt32();
                d.name = f[1].GetString();
                d.goEntry = f[2].GetUInt32();
                std::istringstream in(f[3].GetString());
                std::string tok;
                while (std::getline(in, tok, ','))
                    if (uint32 s = uint32(std::strtoul(tok.c_str(), nullptr, 10)))
                        d.skills.push_back(s);
                d.focus = f[4].GetUInt32();
                defs.push_back(d);
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT skill, item_id FROM arpg_profession_tool ORDER BY skill, item_id"))
            do
            {
                Field* f = r->Fetch();
                if (sObjectMgr->GetItemTemplate(f[1].GetUInt32()))
                    tools.emplace_back(f[0].GetUInt32(), f[1].GetUInt32());
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_defs = defs;
        g_tools = tools;
        return "stations=" + std::to_string(defs.size()) + " tools=" + std::to_string(tools.size());
    }

    void InstallStations()
    {
        new ArpgStationPlayerScript();
    }

    std::vector<std::pair<uint32, std::string>> StationsFor(Player* player)
    {
        std::vector<std::pair<uint32, std::string>> out;
        for (StationDef const& d : Defs())
            if (Uses(player, d))
                out.emplace_back(d.id, d.name);
        return out;
    }

    bool SpawnStation(Player* player, uint32 id, std::string& out)
    {
        if (!sArpgConfig.Get().m9.stationsEnabled)
        {
            out = "workstations are off (Arpg.Stations.Enable)";
            return false;
        }
        std::vector<StationDef> todo;
        for (StationDef const& d : Defs())
            if (id ? d.id == id : Uses(player, d))
                todo.push_back(d);
        if (todo.empty())
        {
            out = id ? "unknown station id " + std::to_string(id) : "none of your professions uses a workstation";
            return false;
        }
        if (player->IsInFlight() || player->GetVehicle() || player->GetTransport())
        {
            out = "cannot set up a workstation here";
            return false;
        }
        uint32 const idle = sArpgConfig.Get().m9.stationIdleS;
        // One station: right in front. Several: a fan in front of the player, Arpg.Stations.Distance away.
        float const dist = sArpgConfig.Get().m9.stationDistance;
        float const spread = todo.size() > 1 ? 2.4f / float(todo.size() - 1) : 0.0f;
        std::string names;
        int placed = 0;
        for (size_t i = 0; i < todo.size(); ++i)
        {
            StationDef const& d = todo[i];
            Remove(Placed(player, d.id));
            float const off = todo.size() > 1 ? -1.2f + spread * float(i) : 0.0f;
            Position pos = player->GetNearPosition(dist, off);
            float const ang = player->GetAngle(&pos) + float(M_PI);   // facing the player
            G3D::Quat rot(0.0f, 0.0f, std::sin(ang / 2.0f), std::cos(ang / 2.0f));
            GameObject* go = player->SummonGameObject(d.goEntry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), ang, rot, idle);
            if (!go)
                continue;
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_placed[player->GetGUID().GetCounter()][d.id] = go->GetGUID();
            }
            ++placed;
            names += (names.empty() ? "" : ", ") + d.name;
            Rec(player, "station spawn id=" + std::to_string(d.id) + " entry=" + std::to_string(d.goEntry));
        }
        if (!placed)
        {
            out = "could not place the workstation";
            return false;
        }
        out = "placed=" + std::to_string(placed) + " " + names;
        return true;
    }

    int ClearStations(Player* player)
    {
        int n = 0;
        for (StationDef const& d : Defs())
            if (GameObject* go = Placed(player, d.id))
            {
                Remove(go);
                ++n;
            }
        std::lock_guard<std::mutex> l(g_lock);
        g_placed.erase(player->GetGUID().GetCounter());
        return n;
    }

    std::string DescribeStations(Player* player)
    {
        std::ostringstream s;
        int n = 0;
        std::ostringstream rows;
        time_t const now = time(nullptr);
        for (StationDef const& d : Defs())
            if (GameObject* go = Placed(player, d.id))
            {
                ++n;
                char buf[32];
                snprintf(buf, sizeof(buf), "%.1f", player->GetDistance(go));
                rows << " | " << d.id << ":" << d.name << " entry=" << d.goEntry << " dist=" << buf << " left="
                     << std::max<long long>(0, (long long)(go->GetRespawnTime() - now)) << "s";
            }
        s << "stations=" << n << rows.str();
        return s.str();
    }

    std::string CheckSpellFocus(Player* player, uint32 spellId)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
        if (!info)
            return "unknown spell " + std::to_string(spellId);
        if (!info->RequiresSpellFocus)
            return "focus=0 found=1";
        // Same search as Spell::SearchSpellFocus.
        GameObject* focus = nullptr;
        Trinity::GameObjectFocusCheck check(player, info->RequiresSpellFocus);
        Trinity::GameObjectSearcher<Trinity::GameObjectFocusCheck> searcher(player, focus, check);
        player->VisitNearbyGridObject(player->GetVisibilityRange(), searcher);
        return "focus=" + std::to_string(info->RequiresSpellFocus) + " found=" + (focus ? "1 entry=" + std::to_string(focus->GetEntry()) : std::string("0"));
    }

    std::vector<uint32> MissingTools(Player* player)
    {
        std::vector<std::pair<uint32, uint32>> tools;
        {
            std::lock_guard<std::mutex> l(g_lock);
            tools = g_tools;
        }
        std::vector<uint32> out;
        for (auto const& t : tools)
            if (player->HasSkill(t.first) && !player->HasItemCount(t.second, 1, true) &&
                std::find(out.begin(), out.end(), t.second) == out.end())
                out.push_back(t.second);
        return out;
    }

    int GiveTools(Player* player, std::string& out)
    {
        std::vector<uint32> const missing = MissingTools(player);
        std::string ids;
        int n = 0;
        for (uint32 item : missing)
        {
            bool mailed = false;
            if (GiveItem(player, item, 1, 0, "Your profession tools", mailed, false))
            {
                ++n;
                ids += (ids.empty() ? "" : ",") + std::to_string(item);
            }
        }
        out = "tools given=" + std::to_string(n) + (ids.empty() ? "" : " " + ids);
        Rec(player, out);
        return n;
    }
}
