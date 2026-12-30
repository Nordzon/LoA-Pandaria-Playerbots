#include "World/FlightCatchUp.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Chat.h"
#include "DBCStores.h"
#include "Loot/ZoneLevels.h"
#include "MapManager.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Test/TestEvents.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <cstdlib>
#include <mutex>
#include <unordered_map>

namespace Arpg::World
{
    namespace
    {
        std::once_flag g_once;
        std::unordered_map<uint32, uint32> g_nodeZone;   // taxi node -> zone id (from its position)

        // A capital counts as the zone around it. Its own zone id shows up only while its indoor map is loaded (Ironforge: 31 or
        // Dun Morogh's 2, by chance at each server start), and a starting path must not count as a high-level zone.
        uint32 LevelZone(uint32 zone)
        {
            switch (zone)
            {
                case 1537: return 1;      // Ironforge -> Dun Morogh
                case 1519: return 12;     // Stormwind -> Elwynn Forest
                case 1657: return 141;    // Darnassus -> Teldrassil
                case 3557: return 3524;   // The Exodar -> Azuremyst Isle
                case 1637: return 14;     // Orgrimmar -> Durotar
                case 1638: return 215;    // Thunder Bluff -> Mulgore
                case 1497: return 85;     // Undercity -> Tirisfal Glades
                case 3487: return 3430;   // Silvermoon -> Eversong Woods
                default:   return zone;
            }
        }

        void Build()
        {
            for (uint32 i = 1; i < sTaxiNodesStore.GetNumRows(); ++i)
                if (TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(i))
                    g_nodeZone[n->ID] = LevelZone(sMapMgr->GetZoneId(PHASEMASK_NORMAL, n->map_id, n->x, n->y, n->z));
        }

        int ZoneMin(uint32 node)
        {
            auto it = g_nodeZone.find(node);
            if (it == g_nodeZone.end() || !it->second)
                return 0;
            return Arpg::Loot::ZoneLevelsFor(it->second).minLevel;
        }

        bool ForTeam(uint32 node, uint32 team)
        {
            uint8 const field = uint8((node - 1) / 8);
            uint8 const submask = uint8(1 << ((node - 1) % 8));
            if (field >= TaxiMaskSize)
                return false;
            TaxiMask const& mask = team == ALLIANCE ? sAllianceTaxiNodesMask : sHordeTaxiNodesMask;
            return (mask[field] & submask) != 0;
        }

        // Every node of the player's faction on map `mapId` whose zone starts below `belowLevel`.
        uint32 Grant(Player* player, uint32 mapId, int belowLevel)
        {
            uint32 added = 0;
            uint32 const team = player->GetTeam();
            for (auto const& [node, zone] : g_nodeZone)
            {
                TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(node);
                if (!n || n->map_id != mapId || !ForTeam(node, team) || player->m_taxi.IsTaximaskNodeKnown(node))
                    continue;
                int const min = ZoneMin(node);
                if (min <= 0 || min >= belowLevel)
                    continue;
                if (player->m_taxi.SetTaximaskNode(node))
                    ++added;
            }
            return added;
        }

        void Tell(Player* player, uint32 added)
        {
            if (!added || !player->GetSession())
                return;
            WorldPacket msg(SMSG_NEW_TAXI_PATH, 0);
            player->GetSession()->SendPacket(&msg);
            ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccff[ARPG]|r %u more flight path%s in lower-level zones learned.",
                added, added == 1 ? "" : "s");
        }

        void LearnedHook(Player* player, uint32 node)
        {
            if (!player || !sArpgConfig.Get().m9.taxiCatchUp)
                return;
            uint32 const added = CatchUpFrom(player, node);
            Tell(player, added);
            Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "flight catchup node=" + std::to_string(node) +
                " added=" + std::to_string(added));
        }

        class ArpgFlightCatchUpScript : public PlayerScript
        {
        public:
            ArpgFlightCatchUpScript() : PlayerScript("arpg_flight_catchup") { }

            void OnLogin(Player* player) override
            {
                if (!player || !sArpgConfig.Get().m9.taxiCatchUp)
                    return;
                Tell(player, CatchUpAll(player));
            }
        };
    }

    uint32 CatchUpFrom(Player* player, uint32 node)
    {
        std::call_once(g_once, Build);
        TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(node);
        int const min = ZoneMin(node);
        if (!player || !n || min <= 0)
            return 0;
        return Grant(player, n->map_id, min);
    }

    uint32 CatchUpAll(Player* player)
    {
        std::call_once(g_once, Build);
        if (!player)
            return 0;
        std::unordered_map<uint32, int> top;   // map -> highest zone start among the known paths
        for (auto const& [node, zone] : g_nodeZone)
        {
            if (!player->m_taxi.IsTaximaskNodeKnown(node))
                continue;
            TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(node);
            int const min = ZoneMin(node);
            if (n && min > top[n->map_id])
                top[n->map_id] = min;
        }
        uint32 added = 0;
        for (auto const& [mapId, min] : top)
            if (min > 0)
                added += Grant(player, mapId, min);
        return added;
    }

    std::string TestReset(Player* player)
    {
        std::string zeros;
        for (int i = 0; i < TaxiMaskSize; ++i)
            zeros += "0 ";
        player->m_taxi.LoadTaxiMask(zeros);
        player->m_taxi.InitTaxiNodesForLevel(player->GetRace(), player->GetClass(), player->GetLevel());
        return "ok taxi reset";
    }

    std::string TestLearnAt(Player* player, int level)
    {
        std::call_once(g_once, Build);
        uint32 const mapId = player->GetMapId();
        uint32 best = 0;
        int bestMin = 0;
        for (auto const& [node, zone] : g_nodeZone)
        {
            TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(node);
            int const min = ZoneMin(node);
            if (!n || n->map_id != mapId || min <= 0 || !ForTeam(node, player->GetTeam()) || player->m_taxi.IsTaximaskNodeKnown(node))
                continue;
            if (!best || std::abs(min - level) < std::abs(bestMin - level))
            {
                best = node;
                bestMin = min;
            }
        }
        if (!best)
            return "no flight path found";
        player->m_taxi.SetTaximaskNode(best);
        LearnedHook(player, best);
        uint32 known = 0, higher = 0, lower = 0;
        std::string higherNodes;   // node:zone:min of each "higher" path (diagnostic, 82-flight-catchup)
        for (auto const& [node, zone] : g_nodeZone)
        {
            TaxiNodesEntry const* n = sTaxiNodesStore.LookupEntry(node);
            if (!n || n->map_id != mapId || !player->m_taxi.IsTaximaskNodeKnown(node) || node == best)
                continue;
            ++known;
            int const min = ZoneMin(node);
            if (min >= bestMin)
            {
                ++higher;
                higherNodes += " " + std::to_string(node) + ":" + std::to_string(zone) + ":" + std::to_string(min);
            }
            else if (min > 0)
                ++lower;
        }
        return "ok taxi node=" + std::to_string(best) + " zoneMin=" + std::to_string(bestMin) + " lower=" + std::to_string(lower) +
            " higher=" + std::to_string(higher) + " known=" + std::to_string(known) + (higherNodes.empty() ? "" : " higherNodes=" + higherNodes);
    }

    void InstallFlightCatchUp()
    {
        ArpgHooks::TaxiNodeLearned = &LearnedHook;
        new ArpgFlightCatchUpScript();
    }
}
