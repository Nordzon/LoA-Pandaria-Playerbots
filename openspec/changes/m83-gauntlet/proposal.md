# m83-gauntlet: ten Superuniques in a row in an emptied Ragefire Chasm

## Why
Owner 2027-01-01: "Can we make our own dungeon? ... Fight 10 superuniques in a row and just use Ragefire Chasm as the shell ...
Basically an alternative to leveling." Cramped on purpose ("the whole idea is for it to feel cramped"); "Ideally the minimum
will be 10%. So it's a grind fest."

## What
- Companion menu "Enter the Gauntlet" (also `.gauntlet enter | new | leave`) teleports into an own instance of Ragefire Chasm
  without its stock monsters; leaving brings the character back to where it was. The normal dungeon is unchanged.
- 10 different Superuniques from zones of the character's level (+-2), one at a time: the next appears in the next chamber
  10 s after a kill. Level, health, damage, skills and loot as outside; no zone cap; no solo-dungeon reductions.
- A death: back at the entrance after 8 s (also after releasing the spirit), the opponent at full health.
- XP: a run's kills give at most 50% of a level; finishing lifts a run to at least 10%.
- The last one also drops a purple and rolls for a Unique twice. 15 ore / herb nodes of the character's level per run, in a
  chamber once its opponent is dead.
- With friends: group members join the same run, health grows like in other dungeons, loot is personal.
- Everything tunable: `Arpg.Gauntlet.*`, table `arpg_gauntlet_spot`.

## Out of scope
Ranks / tougher versions, a score list, other dungeons as the shell.
