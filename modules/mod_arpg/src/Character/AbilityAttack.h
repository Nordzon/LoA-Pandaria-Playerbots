// Ability starts the attack (change c2-swing-log, owner 2026-12-02): a Death Knight's client sometimes stops sending the
// attack request (right-click, /startattack: nothing reaches the server; Death Grip unlocks it per mob, a relog fixes it).
// Arpg.Combat.AbilityStartsAttack = 1: when a real player casts a melee-class spell at a hostile unit and is not already
// swinging at it, the server starts the auto-attack itself (as Charge does). Bots are never touched.
// Arpg.Combat.SpellStartsAttack = 1 (owner 2026-12-03): the same for any damaging spell, from any range, except crowd control
// broken by damage (Sap, Polymorph, Sleep, Fear...) and targets held by one.
#ifndef ARPG_CHARACTER_ABILITYATTACK_H
#define ARPG_CHARACTER_ABILITYATTACK_H

namespace Arpg::Character
{
    void InstallAbilityAttack();
}

#endif
