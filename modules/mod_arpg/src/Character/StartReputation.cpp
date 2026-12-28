#include "Character/StartReputation.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "DBCStores.h"
#include "Player.h"
#include "ReputationMgr.h"
#include "ScriptMgr.h"

#include <sstream>
#include <string>

namespace Arpg::Character
{
    namespace
    {
        class ArpgStartReputationScript : public PlayerScript
        {
        public:
            ArpgStartReputationScript() : PlayerScript("arpg_start_reputation") { }

            void OnLogin(Player* player) override
            {
                if (Arpg::Scaling::IsRealPlayer(player))
                    GrantStartReputation(player);
            }
        };
    }

    uint32 GrantStartReputation(Player* player)
    {
        std::istringstream list(sArpgConfig.Get().m9.startNeutralFactions);
        uint32 id = 0, raised = 0;
        while (player && list >> id)
        {
            FactionEntry const* faction = sFactionStore.LookupEntry(id);
            if (!faction || faction->reputationListID < 0)
                continue;
            ReputationMgr& rep = player->GetReputationMgr();
            if (rep.GetRank(faction) != REP_UNFRIENDLY)
                continue;
            // This faction only: no spill-over to its sister factions.
            if (!rep.SetOneFactionReputation(faction, 0.0f, false))
                continue;
            rep.SendState(rep.GetState(faction));
            ++raised;
            Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "start reputation faction=" + std::to_string(id) + " neutral");
        }
        return raised;
    }

    void InstallStartReputation()
    {
        new ArpgStartReputationScript();
    }
}
