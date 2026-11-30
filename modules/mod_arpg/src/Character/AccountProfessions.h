// Account-wide professions (owner 2026-11-30: "make the professions cross-character on the same account? So you don't have
// to re-grind on new toons"). At login a real character gets, from the other characters of its account (as saved in the
// database): every profession it doesn't have, the best skill value / maximum of each, and every profession spell (ranks,
// recipes) any of them knows. Arpg.Professions.AccountWide.
#ifndef ARPG_CHARACTER_ACCOUNTPROFESSIONS_H
#define ARPG_CHARACTER_ACCOUNTPROFESSIONS_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Character
{
    // Returns "account professions skills=.. spells=.." (what changed on this character).
    std::string SyncAccountProfessions(Player* player);
    void InstallAccountProfessions();
}

#endif
