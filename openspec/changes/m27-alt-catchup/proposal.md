# m27-alt-catchup: level up an alt and copy flight paths from the companion

## Why
Owner 2026-12-11: "add a pet option to 'level up' which can take an alt up to the max level of the account with 5 level
increments and the option to copy flight paths where other characters on the same account get listed as Name (Class) Level XX.
So you can shortcut leveling and go to an appropriate zone with an alt right away and also have control of how leveled you
want to be (ex: I want to start a priest at 20 and can craft my own items and start learning the class there)."

## Scope
- Companion menu entry **"Level up / catch up"** (real players, `Arpg.AltCatchUp.Enable`).
- **Level up:** options "Raise to level N" from the next step above the current level up to the account's highest level
  (highest level among the account's *other* characters, capped at the server's max level). Steps of `Arpg.AltCatchUp.Step`
  (5); the account's highest level is always offered even when it is not a multiple of the step. Confirm box, then the
  same path as `.character level` (`GiveLevel`, talents, XP 0): MoP class spells, skills and starting flight paths follow.
  Levels only go up. No gear, gold or quests are given (crafting your own gear is the point).
- **Copy flight paths:** the account's other characters listed as `Name (Class) Level XX`; picking one copies its known flight
  paths that this character's faction can use (alliance / horde node masks; a neutral Pandaren copies none), then the m22
  catch-up runs. The client is told about new paths.
- Test commands over SOAP: `.arpg test altlevel <char> list|<level> [accountMax]`, `.arpg test alttaxi <char> <from> [clear]`.

Out of scope: lowering levels, gear packages, quest completion for skipped zones, copying across accounts.

## Numbers
`Arpg.AltCatchUp.Enable` 1, `Arpg.AltCatchUp.Step` 5, `Arpg.AltCatchUp.CopyTaxi` 1.
