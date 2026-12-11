// Bodyguard Vow (m17-vows, owner 2026-12-06): "a Vow that summons a follower ala Warlock demon, definitely something with
// Taunt, Voidwalker-like HP, something for the healers to play with". Our own guardian creature (Arpg.Vow.BodyguardEntry,
// a Voidwalker copy with npc_arpg_bodyguard) - not a class pet, so any class can have it next to its own pet. It levels with
// the owner, taunts what attacks the owner / group, strikes with energy, and comes back a while after dying. Numbers:
// Arpg.Vow.Bodyguard*. The Mender Vow's healer follower (2026-12-11) shares the summon / follow / resummon code.
#ifndef ARPG_CHARACTER_BODYGUARD_H
#define ARPG_CHARACTER_BODYGUARD_H

#include <string>

class Player;

namespace Arpg::Character
{
    // Once a second per player (from the Vow update): sworn -> keep one Bodyguard with the player; not sworn -> none.
    void BodyguardTick(Player* player, bool sworn);

    // Mender Vow (owner 2026-12-11): the same for the ranged healer follower (npc_arpg_mender, Arpg.Vow.Mender*).
    void MenderTick(Player* player, bool sworn);

    // kind "bodyguard" | "mender": "summoned=0" or "summoned=1 alive=0|1 level=N hp=N/N power=N/N dist=N" (energy / mana).
    // setMana >= 0: the Mender's mana is set first (tests).
    std::string DescribeFollower(Player* player, std::string const& kind, int setMana = -1);

    void InstallBodyguard();
}

#endif
