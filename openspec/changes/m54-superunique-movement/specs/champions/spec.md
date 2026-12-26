## ADDED Requirements

### Requirement: Superunique movement skills
Every Superunique SHALL have one movement skill (undertow, shockwave, crosswind or displace, stable per id), used as every `Arpg.Move.Every`-th ground skill from player level `Arpg.Move.MinLevel`, together with a ground shape. It SHALL NOT stun or do damage of its own.

#### Scenario: Suction and wind
- **WHEN** undertow or crosswind is cast
- **THEN** the player drifts slower than `Arpg.Move.MaxSpeedPct` % of the current run speed, not at all while rooted, and the drift ends with the cast, an interrupt, death or a map change (unit test, 99c)

#### Scenario: Hop and blink
- **WHEN** shockwave or displace is cast
- **THEN** the player is moved halfway through the cast with at least `Arpg.Move.ReactMs` left, only as far as the way is clear of walls, ledges and water (99c; ledges: owner check DR)

#### Scenario: Low level
- **WHEN** the player is below `Arpg.Move.MinLevel`
- **THEN** only the normal ground skills are used (99c)
