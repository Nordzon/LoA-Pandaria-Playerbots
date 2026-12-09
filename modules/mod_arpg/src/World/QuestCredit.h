// Quest credit from dummy spells (change q4-pandaria-quests). Many Pandaria quest items / clickable objects cast a dummy spell whose
// server effect (kill credit, or a second spell that credits and summons) was never scripted, so the objective never moves.
// Table arpg_quest_spell_credit maps such a spell to the credit; spell_script_names binds the spell to spell_arpg_quest_credit.
#ifndef ARPG_WORLD_QUESTCREDIT_H
#define ARPG_WORLD_QUESTCREDIT_H

#include <string>

class Player;

namespace Arpg::World
{
    void InstallQuestCredit();
    std::string LoadQuestCredit();
    // What the script does after the player cast spellId; false (and out says why) when the spell has no row.
    bool ApplyQuestCredit(Player* player, unsigned spellId, std::string& out);
}

#endif
