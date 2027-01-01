## ADDED Requirements

### Requirement: The Gauntlet
The server SHALL offer characters from `Arpg.Gauntlet.MinLevel` an own instance of Ragefire Chasm without stock monsters, with one
Superunique per row of `arpg_gauntlet_spot`, all different, from zones of the character's level.
#### Scenario: Entering
- **WHEN** a level 72 character enters
- **THEN** no stock creature exists there, 10 different opponents are drawn and the first appears after the pause
#### Scenario: One at a time
- **WHEN** an opponent is beaten
- **THEN** the next one appears after `PauseSeconds` at the next spot, never before

### Requirement: Return
Leaving SHALL bring the character back to where it entered from, and an unfinished run SHALL stay open for `ResumeMinutes`.
#### Scenario: Leave and come back
- **WHEN** a character leaves after one kill and enters again
- **THEN** it continues with the second opponent
#### Scenario: The real dungeon
- **WHEN** a character walks into Ragefire Chasm without a Gauntlet
- **THEN** the stock monsters are there

### Requirement: Death
A dead character SHALL be revived at the entrance after `ReviveSeconds` and its opponent SHALL be back at full health.
#### Scenario: Killed by the opponent
- **WHEN** the opponent kills the only player
- **THEN** the player stands alive at the entrance and the same opponent has full health

### Requirement: Experience limits
The kills of a run SHALL give at most `XpCapPct` % of a level, and finishing SHALL lift a run to at least `XpMinPct` %.
#### Scenario: Low level
- **WHEN** a level 20 character beats an opponent
- **THEN** the kill gives 5% of the level
#### Scenario: High level
- **WHEN** a level 85 character finishes with 6% from its kills
- **THEN** it gets the missing 4% as a bonus

### Requirement: Rewards
Opponents SHALL drop normal Superunique loot; the last one also a purple and extra Unique rolls; each chamber SHALL get its share
of `Nodes` ore / herb nodes of the character's level once its opponent is dead.
#### Scenario: A full run
- **WHEN** all opponents are beaten
- **THEN** 15 nodes appeared, the last corpse held a purple and the run is counted

### Requirement: Full kill XP in outgrown zones
Below the max level, open-world monsters of an expansion the character has outgrown SHALL pay their full kill XP instead of the
core's 10 % (`Arpg.Scale.FullXpOldZones`), so a character can level in any zone. Dungeons and Paragon XP keep the core's rule.

#### Scenario: Old world at level 64
- **WHEN** a level 64 character kills an old-world monster of level 65 or 66 in Eastern Plaguelands
- **THEN** it gets ten times what the core's rule would pay
