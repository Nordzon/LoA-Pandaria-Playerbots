// Salvaged Essence for quests (change m70-quest-essence, owner 2026-12-29): every hand-in gives Arpg.Quest.Essence; quests that can
// be handed in again without a daily / weekly limit pay once per day each. Quests done before m70 are paid once at the login.
#ifndef ARPG_LOOT_QUESTESSENCE_H
#define ARPG_LOOT_QUESTESSENCE_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Loot
{
    // Registers the PlayerScript (OnQuestRewarded, OnLogin).
    void InstallQuestEssence();

    // One-time back pay for the quests on the done list; returns the essences given (0 = settled before, off, or none done).
    uint32 QuestEssenceBackPay(Player* player);
    // Tests: forget the character's back pay / paid quests; "quests=<done> settled=<0|1> paid=<n> limited=<n paid today>".
    void ForgetQuestEssence(Player* player);
    std::string DescribeQuestEssence(Player* player);
}

#endif
