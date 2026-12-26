## MODIFIED Requirements

### Requirement: Superunique movement skills
Every Superunique SHALL have one movement skill (undertow, shockwave, crosswind, displace, hook, headwind, carousel or trade places, stable per id), used as every `Arpg.Move.Every`-th ground skill from player level `Arpg.Move.MinLevel`, together with a ground shape. It SHALL NOT stun or do damage of its own.

## ADDED Requirements

### Requirement: Hook
Hook SHALL fill a lane without damage, yank whoever is still in it to the Superunique and follow with the double cross; if the target left the lane, nothing SHALL follow.

#### Scenario: Caught and dodged
- **WHEN** the lane is full with the player inside, or outside
- **THEN** the player is yanked and the double cross starts, or nothing happens (99c)

### Requirement: Headwind and Carousel
Headwind SHALL push away from the Superunique towards a wall of fire, Carousel SHALL drag around it between six cones; both SHALL stay below the player's run speed, stop at a ledge and be interruptible.

#### Scenario: Drift
- **WHEN** either is cast
- **THEN** the player drifts until the cast ends (99c, unit test; ledges and feel: owner check DT)

### Requirement: Trade Places
Trade Places SHALL swap player and Superunique if the way between them is clear, then cast a half-moon that reaches past the player.

#### Scenario: Swap
- **WHEN** it is cast on a player within 35 yd with a clear way
- **THEN** both change places and the half-moon starts afterwards (99c)
