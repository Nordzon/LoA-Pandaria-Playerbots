## ADDED Requirements

### Requirement: Dungeon difficulty slider
Each character SHALL have a dungeon difficulty 0-`Arpg.Difficulty.DungeonMaxLevel` (5), separate from the open-world one.
A 5-man dungeon instance (solo, group or Dungeon Finder; not a rift, not a raid) SHALL fix its difficulty when it first
counts its real players (their rounded average) and raise its monster level by it, at most `Arpg.Difficulty.MaxAbove`
over the players' level. Rewards inside follow the open-world per-level rules with the dungeon difficulty; bosses also give
a `DungeonBossItemPct` (10) % x d chance of one more blue item and start their Unique ladder `DungeonUniquePoints` (5)
points x d higher.

#### Scenario: Solo +3
- WHEN a level-40 player with dungeon difficulty 3 enters a fresh Deadmines
- THEN "instance difficulty map=36 dungeon=3 level=43" is recorded

#### Scenario: Out of range
- WHEN the player asks for dungeon difficulty 9
- THEN the command answers "dungeon difficulty must be 0-5" and nothing changes

#### Scenario: Dungeon level for every dungeon
- WHEN a level-40 player sets the dungeon level 30 and dungeon difficulty 3 and enters a fresh Deadmines
- THEN "instance level map=36 level=30" and "instance difficulty map=36 dungeon=3 level=33" are recorded

#### Scenario: On-level dungeon
- WHEN the dungeon's monsters are already within AutoBalance's skip range of the players and the slider is above 0
- THEN the dungeon is still rescaled to the raised level

#### Scenario: Rift
- WHEN the instance is a rift
- THEN its dungeon difficulty is 0 (rifts keep their own ladder)
