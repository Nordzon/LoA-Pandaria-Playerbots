## ADDED Requirements
### Requirement: Superunique squares
Besides the zone's `Arpg.Superunique.PerZone`, each open-world square of `Arpg.Superunique.SquareSize` yards that a real
player stands in SHALL hold one of the zone's Superuniques, spawned at a pool spawn point inside the square when one is free,
else next to a hostile monster of the square at least 40 yards from the player. A killed one SHALL be replaced after
`Arpg.Superunique.SquareRespawn` seconds; one nobody has been within two squares of for `Arpg.Superunique.SquareLeave`
seconds SHALL be despawned.

#### Scenario: A square gets its Superunique
- WHEN a real player stands in a square of a zone with a pool and the square has none
- THEN one spawns there (marked "square" in `.arpg superunique info`), and further ticks add no second one

#### Scenario: Off
- WHEN SquareSize is 0
- THEN only the per-zone Superuniques spawn

## MODIFIED Requirements
### Requirement: Trash level range
Open-world monsters SHALL scale to the player's level minus a per-monster value in [`Arpg.Scale.LevelBelowMin`,
`Arpg.Scale.LevelBelowMax`] (default -1 .. 4: one above to four below), never below their own level.

#### Scenario: One above
- WHEN Min is -1, Max 4 and a monster's value is -1 for a level-60 player
- THEN it scales to 61 (unit test)

### Requirement: Less swarmy
The worldserver config written by `write-confs.ps1` SHALL set the aggro radius to 60% and the assistance radii to 6 / 18.

#### Scenario: Config
- WHEN write-confs.ps1 runs with defaults
- THEN worldserver.conf has Rate.Creature.Aggro 0.6, CreatureFamilyAssistanceRadius 6, CreatureFamilyFleeAssistanceRadius 18 (manual check)
