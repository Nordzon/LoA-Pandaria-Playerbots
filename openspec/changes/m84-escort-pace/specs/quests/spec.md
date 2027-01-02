## ADDED Requirements

### Requirement: Escorted NPCs keep up with the player
While an NPC walks its path for an escort quest the player has open, it SHALL run at the player's speed on foot, between 7 yd/s and
`Arpg.Escort.MaxSpeed`.

#### Scenario: escort with a data script
- **WHEN** a player accepts an escort quest from an NPC that is scripted to walk
- **THEN** the NPC runs at the player's speed

#### Scenario: escort with a C++ script
- **WHEN** a player accepts an escort quest whose NPC uses the escort AI
- **THEN** the NPC runs at the player's speed

#### Scenario: switched off
- **WHEN** `Arpg.Escort.MatchSpeed` is 0
- **THEN** the NPC walks as scripted

### Requirement: Escorted NPCs wait
An escorted NPC SHALL slow down when its player is more than `Arpg.Escort.WaitRange` yards behind it, and all but stop a third
further; a player in front of it is not behind.

#### Scenario: the player stays behind
- **WHEN** the player stands still while the NPC moves on
- **THEN** the NPC slows down before it is out of reach, and runs again once the player has caught up

### Requirement: Other walks keep their pace
Paths that are not the player's open escort quest SHALL keep their scripted speed.

#### Scenario: a scene
- **WHEN** an NPC walks as part of a scene (Roanauk Icemist, quest 12069)
- **THEN** it walks at its scripted speed
