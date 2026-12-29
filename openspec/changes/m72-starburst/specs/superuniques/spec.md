## ADDED Requirements
### Requirement: Starburst
A Superunique's big cone SHALL be six cones around it with a blast in the middle, cast in two waves.
#### Scenario: Every range
- WHEN the starburst is cast at a player 3 to 40 yd away who stays or runs straight back
- THEN the player is hit
#### Scenario: Second wave
- WHEN the first wave went off
- THEN a second one from the same spot covers the gaps of the first, and the ground the first one hit beyond the blast is safe
#### Scenario: Interrupted
- WHEN the first wave of an interruptible starburst is interrupted
- THEN no wave goes off
### Requirement: Crossfire
A Superunique's big lane SHALL be three waves centred on the player: beams, beams across them, and a grid; its small lane SHALL be one grid.
#### Scenario: Follows the player
- WHEN a wave went off, the fight goes on and it was not the third
- THEN the next one is laid where the player stands at that moment
#### Scenario: Way out
- WHEN a wave is cast at a player who stands still
- THEN the player is hit, and safe ground is within reach in 2.5 s even at half speed
#### Scenario: Interrupted
- WHEN a wave of an interruptible crossfire is interrupted
- THEN no further wave follows
