# m14b-chain-and-dk-fixes

## Why
Owner 2026-12-01, playing the Worgen Death Knight Moyrok in Coldridge Valley:
- "The game is showering me with Blue Daggers ... Perhaps we give blues to quest chains that at least 5 quests long,
  otherwise keep white/green." Three chain rewards in 12 quests, all daggers. Two causes:
  1. Chain length counted the shared trunk: Coldridge branches off one line, so three branch ends each counted 5-7 quests.
  2. Blanks treated Death Knights as plate wearers at every level; no low-level plate blanks exist, so every armour slot
     failed and the reward fell through to the main hand (the worn dagger's kind) about 75% of the time.
- "The DK I made ... is getting Frost presence without having the skill." The core casts Frost Presence on every new DK
  (`playercreateinfo_cast_spell`), before our level-8 gate.

## Scope
- Generator: a chain end needs 5+ quests of its own; a quest counts for one chain end only (longest chains claim first).
  1,211 -> 399 chain ends (21 epic). Other quests keep their normal (white/green) rewards.
- `Core::ArmorSubclassForClass`: Death Knights mail before 40, plate from 40 (matches m15's plate at 40).
- DeathKnight.cpp: on login and level change, unlearn any DK spell known before its `arpg_dk_spell_level` level and drop
  its aura. `.arpg dk info` shows `presence_aura=`.
