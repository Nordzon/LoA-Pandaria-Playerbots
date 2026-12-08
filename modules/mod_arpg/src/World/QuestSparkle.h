// Quest objects sparkle (owner 2026-12-08: Bad Corn / Rotten Apple on the ground were "extremely hard to see"; "fix all at once"). A
// chest (type 3) whose loot holds a needed quest item as a normal drop, or a spellcaster (type 22) / goober (type 10) whose spell (one trigger deep) summons /
// gives kill credit for a monster, creates an item or completes a quest that an open quest of the player still needs. Core hook ArpgHooks::GoQuestSparkle in GameObject's dynamic flags; the client refreshes them on
// every quest update (Player::UpdateForQuestWorldObjects).
#ifndef ARPG_WORLD_QUESTSPARKLE_H
#define ARPG_WORLD_QUESTSPARKLE_H

namespace Arpg::World
{
    void InstallQuestSparkle();
}

#endif
