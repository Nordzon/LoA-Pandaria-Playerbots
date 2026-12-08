// Solo Dungeon Finder (owner 2026-12-08: "an option to queue dungeons solo so I don't have to travel all the way to them.
// Once finished with the dungeon and out - close the instance and return me where I was"). A per-character switch, set by
// ArpgUI's "Solo" box on the Dungeon Finder (".lfgsolo on|off", sent at login too): while on, joining the Dungeon Finder alone
// gives an instant proposal for this character only (core hook ArpgHooks::LfgSolo in LFGMgr::JoinLfg). Teleport in, "Leave
// Dungeon" and the trip back to where the character was are the stock LFG ones.
#ifndef ARPG_DUNGEONS_LFGSOLO_H
#define ARPG_DUNGEONS_LFGSOLO_H

#include "Define.h"

class Player;

namespace Arpg::Dungeons
{
    void InstallLfgSolo();
    void SetLfgSolo(Player* player, bool on);
    bool IsLfgSolo(Player* player);
    // Warlock tank in the Dungeon Finder: ArpgUI's Tank box (".lfgtank on|off"). While on, a warlock joins as Tank (the client
    // itself never sends Tank for a warlock).
    void SetLfgTank(Player* player, bool on);
    bool IsLfgTank(Player* player);
}

#endif
