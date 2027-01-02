#include "World/EscortPace.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/EscortPace.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Player.h"
#include "Scaling/WorldScaling.h"

#include <unordered_map>
#include <vector>

namespace Arpg::World
{
namespace
{
    std::unordered_map<uint32, std::vector<uint32>> SmartEscorts;    // creature entry -> quests its script completes

    bool OnEscort(Creature* npc, Player* player, uint32 quest, bool smart)
    {
        if (smart)
        {
            // Town scenes and patrols walk paths too: only the quest this creature completes, and only while it is open.
            auto itr = SmartEscorts.find(npc->GetEntry());
            if (itr == SmartEscorts.end())
                return false;
            for (uint32 q : itr->second)
                if (player->GetQuestStatus(q) == QUEST_STATUS_INCOMPLETE)
                    return true;
            return false;
        }
        return !quest || player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }

    float FootSpeed(Player* player)
    {
        if (player->IsMounted())
            return Core::EscortRunSpeed * (ArpgHooks::SpeedMultiplier ? ArpgHooks::SpeedMultiplier(player) : 1.0f);
        return player->GetSpeed(MOVE_RUN);
    }

    bool Pace(Creature* npc, Player* player, uint32 quest, bool smart)
    {
        auto const& s = sArpgConfig.Get();
        if (!s.escortMatchSpeed || s.escortExclude.count(npc->GetEntry()) || !Scaling::IsRealPlayer(player) || !player->IsInWorld() ||
            player->GetMap() != npc->GetMap() || player->GetVehicle() || npc->IsFlying() || npc->GetVehicle() ||
            npc->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING) || !OnEscort(npc, player, quest, smart))
            return false;
        float const rate = npc->GetSpeedRate(MOVE_RUN);
        if (rate <= 0.0001f)
            return false;
        float const base = npc->GetSpeed(MOVE_RUN) / rate;
        float const want = Core::EscortSpeed(FootSpeed(player), npc->GetDistance(player), npc->HasInArc(float(M_PI), player),
            player->IsInCombat(), s.escortRules);
        if (Core::EscortSpeedDiffers(npc->GetSpeed(MOVE_RUN), want))
            npc->SetSpeed(MOVE_RUN, want / base, true);
        return true;
    }

    void PaceEnd(Creature* npc) { npc->UpdateSpeed(MOVE_RUN, true); }
}

    void InstallEscortPace()
    {
        ArpgHooks::EscortPace = &Pace;
        ArpgHooks::EscortPaceEnd = &PaceEnd;
    }

    std::string LoadEscortPace()
    {
        // Path start = action 53 (4th parameter: the quest, seldom set); quest credit = 15 (event happens) and 26 (for the group). A
        // timed list's id is the creature's entry and two digits, a negative id a spawn.
        std::unordered_map<uint32, std::vector<uint32>> credits;
        std::unordered_map<uint32, bool> walks;
        uint32 quests = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT CAST(CASE WHEN s.source_type = 9 THEN s.entryorguid DIV 100 WHEN s.entryorguid < 0 THEN c.id "
            "ELSE s.entryorguid END AS SIGNED), CAST(s.action_type AS SIGNED), CAST(IF(s.action_type = 53, s.action_param4, s.action_param1) AS SIGNED) FROM smart_scripts s "
            "LEFT JOIN creature c ON s.entryorguid < 0 AND c.guid = -s.entryorguid "
            "WHERE s.source_type IN (0, 9) AND s.action_type IN (15, 26, 53)"))
            do
            {
                Field* f = r->Fetch();
                uint32 const entry = uint32(f[0].GetInt64());
                uint32 const quest = uint32(f[2].GetInt64());
                if (!entry)
                    continue;
                if (f[1].GetInt64() == 53)
                    walks[entry] = true;
                if (quest)
                    credits[entry].push_back(quest);
            } while (r->NextRow());
        for (auto itr = credits.begin(); itr != credits.end();)
            if (!walks.count(itr->first))
                itr = credits.erase(itr);
            else
                quests += uint32((itr++)->second.size());
        SmartEscorts = std::move(credits);
        return std::to_string(SmartEscorts.size()) + " escort NPCs with a data script (" + std::to_string(quests) + " quest steps)";
    }
}
