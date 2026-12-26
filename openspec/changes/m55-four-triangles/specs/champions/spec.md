## ADDED Requirements

### Requirement: Four triangles
The triangle skill SHALL be four triangles around the Superunique with their tips at it, the first one aimed at the player, and SHALL be switchable in the configuration.

#### Scenario: Standing still
- **WHEN** the triangle skill goes off and the player has not moved
- **THEN** the player is hit (tests 73, 99)

#### Scenario: Between two triangles
- **WHEN** the player stands halfway between two triangles, 5 yd or more from the Superunique
- **THEN** the player is not hit (unit test `groundshapes_m55_four_triangles`)
