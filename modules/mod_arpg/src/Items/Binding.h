// No soulbound (owner 2026-11-29: "remove the soulbound mechanic completely ... I'm cool with transferring some gear across
// toons"): with Arpg.Items.NoBinding, bind-on-pickup / -equip / -use items do not bind (quest items and account-bound
// heirlooms keep theirs), and items already soulbound in a character's bags are freed at login. The client side (tooltip
// line, "will bind it to you" prompts) comes from the client patch's Item-sparse.db2 (build-client-patch.py).
#ifndef ARPG_ITEMS_BINDING_H
#define ARPG_ITEMS_BINDING_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Items
{
    // Startup / .arpg reload: template Bonding 1-3 -> 0 (or back to stock when switched off). "binding off=.. kept=..".
    std::string ApplyNoBinding();
    // Frees the player's soulbound items whose template no longer binds. Returns how many.
    int UnbindItems(Player* player);
    // "bonding item=.. now=.. stock=.."
    std::string DescribeBonding(uint32 itemId);
    void InstallNoBinding();
}

#endif
