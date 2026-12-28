// m68-start-reputation (owner 2026-12-28: "grant characters the required rep to begin this line from the start"). Some towns
// belong to a faction that starts Unfriendly with its own side (Mag'har in Garadar, Kurenai in Telaar): quest givers show red
// and don't talk until a chain elsewhere is done. A real player gets such a faction to Neutral at login; Hostile (the other
// side's faction) and anything from Neutral up stay as they are. Arpg.Reputation.StartNeutral.
#ifndef ARPG_CHARACTER_STARTREPUTATION_H
#define ARPG_CHARACTER_STARTREPUTATION_H

#include "Define.h"

class Player;

namespace Arpg::Character
{
    void InstallStartReputation();
    // Raises the listed factions from Unfriendly to Neutral; returns how many changed. Used at login and by the test command.
    uint32 GrantStartReputation(Player* player);
}

#endif
