## ADDED Requirements
### Requirement: Imps and companion leave while flying
While a player is on a flying mount or a taxi, their Wild Imps and loot companion SHALL be out of the world, and SHALL return when
the player lands alive; Wild Imps return with the casts they had left. A ground mount SHALL leave them out.

#### Scenario: Flying mount
- WHEN a character with two Wild Imps and the companion out mounts a flying mount
- THEN all three are gone, and after dismounting two imps and the companion are back (99b-flying-pets)

#### Scenario: Ground mount
- WHEN the same character mounts a ground mount
- THEN the imps and the companion stay (99b-flying-pets)