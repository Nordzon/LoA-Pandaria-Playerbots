// Death Knights from level 1 (change m15-death-knight-level-one, owner 2026-12-01: "similar to other classes where you
// start from level 1"). StartHeroicPlayerLevel 1 (write-confs); start: Deathknell (Horde) / Coldridge Valley (Alliance) /
// Wandering Isle (Pandaren) in playercreateinfo (SQL). This module:
//  - spell levels: arpg_dk_spell_level rewrites the loaded SpellInfo levels (startup, .arpg reload; originals kept),
//  - plate from 40: the Death Knight's Plate Mail row of SkillRaceClassInfo gets ReqLevel 40 (Warriors / Paladins have it),
//  - class-only starting steps: arpg_dk_quest_skip rows are marked done without rewards once their prerequisite is turned
//    in, then the chain's next quest goes into the log (login + every quest reward),
//  - starting gear: the race's Warrior outfit instead of the level-55 Acherus outfit (OnCreate),
//  - m32 weapon scaling: damage of DK spells without weapon damage (+ the DK's Ghoul / Gargoyle / Army) x the weapon
//    factor (Core/WeaponScaling; arpg_weapon_ref, arpg_dk_weapon_scaling; Arpg.DeathKnight.Weapon*).
#ifndef ARPG_CHARACTER_DEATHKNIGHT_H
#define ARPG_CHARACTER_DEATHKNIGHT_H

#include "Define.h"

#include <string>

class Player;

namespace Arpg::Character
{
    void InstallDeathKnight();
    // Startup and .arpg reload: spell levels, quest skips, the plate row. One-line summary.
    std::string LoadDeathKnight();
    // .arpg dk info: level, zone, plate, known kit spells, skipped quests.
    std::string DescribeDeathKnight(Player* player);
    // Runs the quest skip now (tests); returns how many quests were marked done or given.
    int RunDeathKnightQuestSkip(Player* player);
    // m32: .arpg dk weapon - the weapon factor and its parts (dps, AP, reference, weapon damage %).
    std::string DescribeDkWeapon(Player* player);
    bool DkWeaponScales(uint32 spellId);
    // The normal (blue) weapon dps of a level from arpg_weapon_ref; 0 = table empty. Also used by Enhancement (m49).
    double WeaponReferenceDps(uint32 level, bool twoHand);
}

#endif
