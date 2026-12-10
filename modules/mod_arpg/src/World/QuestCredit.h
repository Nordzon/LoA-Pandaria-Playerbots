// Quest credit from dummy spells (change q4-pandaria-quests). Many Pandaria quest items / clickable objects cast a dummy spell whose
// server effect (kill credit, or a second spell that credits and summons) was never scripted, so the objective never moves.
// Table arpg_quest_spell_credit maps such a spell to the credit; spell_script_names binds the spell to spell_arpg_quest_credit.
// Table arpg_quest_area_credit: entering an area gives an "explore" credit whose bunny / area trigger is missing.
// Table arpg_quest_kill_credit: killing a creature gives N credits (stands in for vehicle scenes, e.g. "kill 200 mantid while flying").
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
    // "Explore" credits of areaId (table arpg_quest_area_credit) for the quests the player has open; false if no row.
    bool ApplyAreaCredit(Player* player, unsigned areaId, std::string& out);
    // "Pass by / fly through" credits (table arpg_quest_pass_credit) for spawns near the player now; returns credits given.
    unsigned CheckQuestPassCredit(Player* player);
    // Kill credits of a creature entry (table arpg_quest_kill_credit) for the quests the player has open; false if no row.
    bool ApplyKillCredit(Player* player, unsigned entry, std::string& out);
}

#endif
