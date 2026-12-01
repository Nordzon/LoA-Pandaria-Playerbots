# m15b-dk-pandaren-start

## Why
Owner 2026-12-01: "add that for Panda DK's". Every other Pandaren class gets its "Starting quest" create-cast on the
Wandering Isle; a Pandaren Death Knight (new in m15) got none, so it arrived with no quest.

## Scope
- The Pandaren Death Knight starts like the Pandaren Warrior whose outfit it wears: create-casts 107922 (QUEST_START
  "Much to Learn" 30045) and 108059 (destroy the Trainee's Sword 73210); quests 30045 and "The Lesson of the Iron Bough"
  30038 allow Death Knights (AllowableClasses 1 -> 33). SQL `2026_12_01_05_arpg_dk_pandaren_start.sql`.
- DeathKnight.cpp: after the first-login outfit swap, cast the race/class create spells again (the core casts them before
  the swap, which would hand the sword back). Frost Presence re-cast is removed again by the early-spell pass.
