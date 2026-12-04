// m21-hearthstone (owner 2026-12-05): the Hearthstone (spell 8690) has a short cooldown, Arpg.Hearthstone.CooldownSec
// (60). When the cast finishes the stock 30-minute spell + category cooldown is replaced by the short one and the client
// gets the new timer (SMSG_SPELL_COOLDOWN), so the button shows it too.
#ifndef ARPG_CHARACTER_HEARTHSTONE_H
#define ARPG_CHARACTER_HEARTHSTONE_H

namespace Arpg::Character
{
    void InstallHearthstone();
}

#endif
