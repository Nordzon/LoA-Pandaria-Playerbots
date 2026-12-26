## ADDED Requirements

### Requirement: Ground shapes with safe spots inside
The checkers and meteor shapes SHALL reach further than a player can run during the cast, and SHALL leave safe spots within a few yards of the target.

#### Scenario: Board and impacts
- **WHEN** a Superunique casts checkers or meteors on a player (big or small)
- **THEN** a spot that is hit exists beyond the running distance, and a safe spot lies within 5 yd of the middle (unit test `groundshapes_m53_too_big_to_leave_but_safe_spots_near`)

### Requirement: Six cones and double cross
The small cone SHALL be six cones around the Superunique, the first one aimed at the player; the cross SHALL be drawn and hit twice, 45 degrees apart. Both SHALL be switchable in the configuration.

#### Scenario: Small cone
- **WHEN** the small cone goes off and the player has not moved
- **THEN** the player is hit; between two cones there is no hit (test 99, unit test)

#### Scenario: Double cross
- **WHEN** a player stands within 3.5 yd of the Superunique as the cross goes off
- **THEN** the player is hit (unit test)
