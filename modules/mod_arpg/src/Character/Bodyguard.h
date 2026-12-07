// Bodyguard Vow (m17-vows, owner 2026-12-06): "a Vow that summons a follower ala Warlock demon, definitely something with
// Taunt, Voidwalker-like HP, something for the healers to play with". Our own guardian creature (Arpg.Vow.BodyguardEntry,
// a Voidwalker copy with npc_arpg_bodyguard) - not a class pet, so any class can have it next to its own pet. It levels with
// the owner, taunts what attacks the owner / group, strikes with energy, and comes back a while after dying. Numbers:
// Arpg.Vow.Bodyguard*.
#ifndef ARPG_CHARACTER_BODYGUARD_H
#define ARPG_CHARACTER_BODYGUARD_H

#include <string>

class Player;

namespace Arpg::Character
{
    // Once a second per player (from the Vow update): sworn -> keep one Bodyguard with the player; not sworn -> none.
    void BodyguardTick(Player* player, bool sworn);

    // "summoned=0|1 alive=0|1 level=N hp=N/N energy=N dist=N"
    std::string DescribeBodyguard(Player* player);

    void InstallBodyguard();
}

#endif
