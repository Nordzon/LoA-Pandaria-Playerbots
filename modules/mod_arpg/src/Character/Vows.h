// Vows (change m17-vows, owner 2026-12-03): play-style powers with a price, sworn at the companion. A Vow = effect lines
// (our affix effects) + carrier auras with our amounts (summed per spell over the sworn Vows) + a change to heals from
// others. Slot 0 from Arpg.Vow.MinLevel (20), slot 1 from Arpg.Vow.SecondSlotLevel (80); any class, any Vow; switching
// waits Arpg.Vow.SwitchCooldown seconds (0 = free). Stored in character_arpg_vow, re-applied at login and kept up (death,
// dispels) by a 2-second check.
#ifndef ARPG_CHARACTER_VOWS_H
#define ARPG_CHARACTER_VOWS_H

#include "Define.h"

#include <string>
#include <utility>
#include <vector>

class Player;

namespace Arpg::Character
{
    std::string LoadVows();
    void InstallVows();

    struct VowInfo
    {
        uint32 id = 0;
        std::string name;
        std::string boon;
        std::string price;
        std::string requirement;   // m17b: '' | 'mana' | 'no_mana' (Core::VowAllowed)
        std::string category;   // m17b: general | healer | dot | mana | mechanic
        uint32 spell = 0;       // the Vow's buff (its icon in the Vow window)
    };
    std::vector<VowInfo> AllVows();
    // m17b: may this character swear that Vow (its requirement)? False + why ("needs a spec that uses mana").
    bool VowAllowedFor(Player* player, VowInfo const& vow, std::string& why);
    // Slots the character has now (0, 1 or 2) and the Vow in each (0 = none).
    int VowSlots(Player* player);
    uint32 SwornVow(Player* player, int slot);
    // Swears Vow `vow` in `slot` (0 = clear the slot). force = skip the switch cooldown (tests). False + why if refused.
    bool SetVow(Player* player, int slot, uint32 vow, bool force, std::string& out);
    // "slots=<n> | slot0=<id>:<name> | lines=<effect>=<v>,... | auras=<spell>:<amount live>,... | ext_heal=<pct>"
    std::string DescribeVows(Player* player);
    // A one-line text per slot for the companion / .vow.
    std::vector<std::string> VowSummary(Player* player);
    // m17b: the Vow window's hidden lines (ArpgUI Vows.lua):
    //   ARPGO|head|slots|vow1|vow2|minLevel|secondLevel|level|wait1|wait2|inCombat
    //   ARPGO|vow|id|category|spell|allowed|why|name|boon|price      ...      ARPGO|end
    std::vector<std::string> VowWindowData(Player* player);
}

#endif
