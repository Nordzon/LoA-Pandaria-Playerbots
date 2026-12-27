## ADDED Requirements

### Requirement: Nodes of the players' level in upscaled zones
In an open-world zone whose own level range is below the highest real player near a herb or ore spot, the spot SHALL hold a node of that
player's level, at most the zone's scaling cap; a configurable share of the spots keeps its own node.

#### Scenario: Level 64 in Eastern Plaguelands
- **WHEN** a level 64 character is near herb and ore spots there
- **THEN** they are Fel Iron, Felweed or Dreaming Glory and give those materials (test 68b)

#### Scenario: Zone cap
- **WHEN** the character is level 90
- **THEN** the spots hold level 73-75 nodes, not higher ones (test 68b)

#### Scenario: Zone at its own level
- **WHEN** the highest character near is within the zone's level range
- **THEN** every spot holds its own node (test 68b)

### Requirement: Leather and cloth of scaled monsters
Leather and cloth of a scaled open-world monster SHALL be those of the monster's level, except for the same configurable share.

#### Scenario: Scaled monster
- **WHEN** a monster scaled to 60-67 would give Thick Leather or Runecloth
- **THEN** it gives Knothide Leather or Netherweave Cloth (test 68b)
