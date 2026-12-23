// Superunique ground mechanics and skill pool (change m13-superunique-mechanics, owner 2026-11-30, reviewed live).
// Every Superunique has two ground mechanics - one interruptible, one not - picked from arpg_mechanic_shape by its id. A
// mechanic is a real 5 s cast on the Superunique (carrier spells, cast bar; the non-interruptible one shows the shield)
// plus Earthquake markers built from circles (Core/GroundShapes) that stay where they were cast. Interrupted -> the
// markers vanish. Completed (or not interruptible) -> an explosion on every circle and a hit of 90% of current health on
// everyone inside circles 5% smaller than drawn (the loot companion half). Always aimed at the real player.
// Skills: two targeted skills from arpg_superunique_skill by id, plus a stun of at most 2 s from player level 60.
// ArpgUI Mechanics.lua reads the hidden lines "ARPGM|start|interruptible|ms|shape|name" and "ARPGM|end|result|damage".
#ifndef ARPG_MONSTERS_MECHANICS_H
#define ARPG_MONSTERS_MECHANICS_H

#include "Define.h"

#include <string>
#include <vector>

class Creature;
class Player;

namespace Arpg::Monsters
{
    std::string LoadMechanicData();
    void InstallMechanics();

    // From the Superunique tick, for a Superunique fighting this (real) player: starts a mechanic when one is due.
    void MechanicTick(Player* player, Creature* superunique, uint32 superuniqueId);
    // Starts one now (tests / owner): shape name, interruptible or not, small (m18: 2 s, % of max health, interruptible).
    bool ForceMechanic(Player* player, Creature* superunique, std::string const& shape, bool interruptible, bool isSmall,
                       std::string& out);
    // m42: a dungeon boss's ground skill - quick = its small interruptible one, else its slow one that can't be interrupted;
    // hitPct instead of Arpg.Mechanic.SmallHitPct / HitPct. Shapes are stable per creature entry.
    bool BossMechanic(Player* player, Creature* boss, bool quick, int hitPct, std::string& out);
    // The same as MechanicActive, for creatures in instances (guids repeat between copies of a dungeon).
    bool MechanicRunning(Creature* creature);
    // Forgets a running skill too (a new fight after a wipe).
    void AbandonMechanic(Creature* creature);
    // Drops the creature's mechanic state (death / despawn); its markers expire on their own.
    void ForgetMechanics(uint64 creatureGuid);
    // A ground mechanic of this creature is being cast right now.
    bool MechanicActive(uint64 creatureGuid);
    // A ground mechanic may start now (the Superunique tick interrupts the mob's own cast for it).
    bool MechanicDue(uint64 creatureGuid);
    // "interruptible=<shape> solid=<shape> small=<shape>,<shape>" for a Superunique id.
    std::string DescribeMechanics(uint32 superuniqueId);

    struct PoolSkill { uint32 spell = 0; uint8 kind = 0; uint32 everyMs = 0; uint32 damagePct = 0; uint8 minLevel = 1; bool stun = false; };
    // Two targeted skills from the pool (stable per id) plus a stun from Arpg.Mechanic.StunLevel. Empty pool -> empty.
    std::vector<PoolSkill> SkillsFor(uint32 superuniqueId, int playerLevel);
}

#endif
