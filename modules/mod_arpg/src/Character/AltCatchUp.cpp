#include "Character/AltCatchUp.h"

#include "ArpgConfig.h"
#include "Core/AltCatchUp.h"
#include "Test/TestEvents.h"
#include "World/FlightCatchUp.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Log.h"
#include "Player.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <algorithm>

namespace Arpg::Character
{
    namespace
    {
        // Can a character of `team` use flight path `node` (the game's per-faction node masks)?
        bool NodeForTeam(uint32 node, uint32 team)
        {
            if (node == 0 || (team != ALLIANCE && team != HORDE))
                return false;
            uint32 const field = (node - 1) / 8;
            uint8 const submask = uint8(1 << ((node - 1) % 8));
            if (field >= TaxiMaskSize)
                return false;
            TaxiMask const& mask = team == ALLIANCE ? sAllianceTaxiNodesMask : sHordeTaxiNodesMask;
            return (mask[field] & submask) != 0;
        }
    }

    std::string AccountMate::Label() const
    {
        ChrClassesEntry const* c = sChrClassesStore.LookupEntry(classId);
        std::string const cls = c && c->name && *c->name ? std::string(c->name) : "class " + std::to_string(classId);
        return name + " (" + cls + ") Level " + std::to_string(level);
    }

    std::vector<AccountMate> AccountMates(Player* player)
    {
        std::vector<AccountMate> out;
        if (!player || !player->GetSession())
            return out;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT guid, name, class, level FROM characters WHERE account = %u AND guid <> %u "
            "ORDER BY level DESC, name", player->GetSession()->GetAccountId(), player->GetGUID().GetCounter()))
            do
            {
                Field* f = r->Fetch();
                AccountMate m;
                m.guid = f[0].GetUInt32();
                m.name = f[1].GetString();
                m.classId = f[2].GetUInt8();
                m.level = f[3].GetUInt8();
                out.push_back(m);
            } while (r->NextRow());
        return out;
    }

    int AccountMaxLevel(Player* player)
    {
        int best = 0;
        for (AccountMate const& m : AccountMates(player))
            best = std::max(best, int(m.level));
        return best;
    }

    std::vector<int> AltLevelOptions(Player* player, int accountMax)
    {
        if (!player)
            return {};
        if (accountMax < 0)
            accountMax = AccountMaxLevel(player);
        return Arpg::Core::AltLevelOptions(int(player->GetLevel()), accountMax, sArpgConfig.Get().m9.altCatchUpStep,
            sArpgConfig.Get().scale.maxLevel);
    }

    bool RaiseAlt(Player* player, int level, std::string& why, int accountMax)
    {
        if (!player)
            return why = "no character", false;
        std::vector<int> const options = AltLevelOptions(player, accountMax);
        if (std::find(options.begin(), options.end(), level) == options.end())
            return why = options.empty() ? "no character on this account is above your level" :
                "level " + std::to_string(level) + " is not offered (up to " + std::to_string(options.back()) + ")", false;
        uint8 const old = player->GetLevel();
        // As the core's `.character level` (cs_character HandleCharacterLevel): spells, skills, talents, starting paths.
        player->GiveLevel(uint8(level));
        player->InitTalentForLevel();
        player->SetUInt32Value(PLAYER_FIELD_XP, 0);
        TC_LOG_INFO("server.worldserver", "[ARPG] alt catch-up: %s raised %u -> %d", player->GetName().c_str(), uint32(old), level);
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "alt level " + std::to_string(old) + "->" + std::to_string(level));
        return true;
    }

    int CopyFlightPaths(Player* player, uint32 fromGuid, std::string& why)
    {
        if (!player || !player->GetSession())
            return why = "no character", -1;
        uint32 const team = player->GetTeam();
        if (team != ALLIANCE && team != HORDE)
            return why = "choose a faction first", -1;
        QueryResult r = CharacterDatabase.PQuery("SELECT taximask FROM characters WHERE guid = %u AND account = %u AND guid <> %u",
            fromGuid, player->GetSession()->GetAccountId(), player->GetGUID().GetCounter());
        if (!r)
            return why = "not a character on this account", -1;
        uint32 copied = 0, otherFaction = 0;
        for (uint32 node : Arpg::Core::TaxiMaskNodes(r->Fetch()[0].GetString()))
        {
            if (!sTaxiNodesStore.LookupEntry(node) || player->m_taxi.IsTaximaskNodeKnown(node))
                continue;
            if (!NodeForTeam(node, team))
            {
                ++otherFaction;
                continue;
            }
            if (player->m_taxi.SetTaximaskNode(node))
                ++copied;
        }
        uint32 const caught = sArpgConfig.Get().m9.taxiCatchUp ? Arpg::World::CatchUpAll(player) : 0;
        if (copied + caught)
        {
            WorldPacket msg(SMSG_NEW_TAXI_PATH, 0);
            player->GetSession()->SendPacket(&msg);
        }
        why = "copied=" + std::to_string(copied) + " caughtup=" + std::to_string(caught) + " otherfaction=" + std::to_string(otherFaction);
        TC_LOG_INFO("server.worldserver", "[ARPG] alt catch-up: %s flight paths from guid %u: %s", player->GetName().c_str(), fromGuid,
            why.c_str());
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "alt taxi " + why);
        return int(copied + caught);
    }
}
