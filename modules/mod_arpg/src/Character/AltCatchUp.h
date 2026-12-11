// m27-alt-catchup (owner 2026-12-11): the companion raises an alt to any step up to the account's highest level and copies
// flight paths from another character on the account. Level options and mask parsing: Core/AltCatchUp. Menu: Loot/LootPet.
#ifndef ARPG_CHARACTER_ALTCATCHUP_H
#define ARPG_CHARACTER_ALTCATCHUP_H

#include "Define.h"

#include <string>
#include <vector>

class Player;

namespace Arpg::Character
{
    struct AccountMate
    {
        uint32 guid = 0;
        std::string name;
        uint8 classId = 0;
        uint8 level = 0;
        std::string Label() const;   // "Name (Class) Level XX"
    };

    // The account's other characters, highest level first.
    std::vector<AccountMate> AccountMates(Player* player);
    // Highest level among the account's other characters (0 when there are none).
    int AccountMaxLevel(Player* player);
    // Levels the character may be raised to; `accountMax` < 0 = read it from the account.
    std::vector<int> AltLevelOptions(Player* player, int accountMax = -1);
    // Raises the character to `level` if it is one of the options; false + `why` otherwise.
    bool RaiseAlt(Player* player, int level, std::string& why, int accountMax = -1);
    // Copies the flight paths of account mate `fromGuid` this character's faction can use, then runs the m22 catch-up.
    // Returns how many paths were new (copied + caught up); -1 + `why` on refusal.
    int CopyFlightPaths(Player* player, uint32 fromGuid, std::string& why);
}

#endif
