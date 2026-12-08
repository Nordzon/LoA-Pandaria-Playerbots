#include "Dungeons/LfgSolo.h"

#include "ArpgHooks.h"
#include "Player.h"
#include "LFG.h"
#include "SharedDefines.h"

#include <mutex>
#include <unordered_set>

namespace Arpg::Dungeons
{
    namespace
    {
        // In memory only: ArpgUI keeps the box in ArpgUIDB and sends it again at every login.
        std::mutex g_lock;
        std::unordered_set<uint64> g_solo;
        std::unordered_set<uint64> g_tank;

        bool LfgSoloHook(Player* player)
        {
            return IsLfgSolo(player);
        }

        void LfgRolesHook(Player* player, uint8& roles)
        {
            if (player && player->GetClass() == CLASS_WARLOCK && IsLfgTank(player))
                roles = uint8((roles & lfg::PLAYER_ROLE_LEADER) | lfg::PLAYER_ROLE_TANK);
        }

        void SetIn(std::unordered_set<uint64>& set, Player* player, bool on)
        {
            if (!player)
                return;
            std::lock_guard<std::mutex> guard(g_lock);
            if (on)
                set.insert(player->GetGUID().GetCounter());
            else
                set.erase(player->GetGUID().GetCounter());
        }

        bool IsIn(std::unordered_set<uint64> const& set, Player* player)
        {
            if (!player)
                return false;
            std::lock_guard<std::mutex> guard(g_lock);
            return set.count(player->GetGUID().GetCounter()) != 0;
        }
    }

    void SetLfgSolo(Player* player, bool on) { SetIn(g_solo, player, on); }
    bool IsLfgSolo(Player* player) { return IsIn(g_solo, player); }
    void SetLfgTank(Player* player, bool on) { SetIn(g_tank, player, on); }
    bool IsLfgTank(Player* player) { return IsIn(g_tank, player); }

    void InstallLfgSolo()
    {
        ArpgHooks::LfgSolo = &LfgSoloHook;
        ArpgHooks::LfgRoles = &LfgRolesHook;
    }
}
