## ADDED Requirements
### Requirement: Enhancement with a shield
A character with Mental Quickness and a shield SHALL get, each part with its own setting: Lava Lash bonuses and Flame Shock spread from the main hand, the Flametongue passive on the shield (when Flametongue Weapon is known), a higher Maelstrom Weapon proc rate, and the main weapon's weapon damage % affix a second time.

#### Scenario: Shield on
- **WHEN** the shaman equips a shield
- **THEN** magic damage is 7% higher, Maelstrom Weapon procs at the configured rate and the main weapon's Cruel counts twice (GM 93c)

#### Scenario: Flametongue cast with a shield
- **WHEN** the shaman casts Flametongue Weapon while the shield counts as carrying it
- **THEN** the main hand gets the imbue as usual and the player is told that the shield carries it automatically (GM 93c)

#### Scenario: A blocked hit
- **WHEN** the shield blocks a hit
- **THEN** the attacker takes the Flametongue hit at the configured percentage (GM 93c)

#### Scenario: Lava Lash without an off-hand weapon
- **WHEN** Lava Lash hits a target with Flame Shock and the off hand holds no weapon
- **THEN** Flame Shock spreads to enemies near the target (GM 93c)

#### Scenario: Shield off
- **WHEN** the shield is taken off or a part is switched off
- **THEN** that part ends within about a second (GM 93c)

### Requirement: Weapon damage affixes multiply
Several weapon damage % affixes SHALL multiply in the weapon scaling of Enhancement and Death Knights, as they do on weapon strikes.

#### Scenario: Two lines of 50%
- **WHEN** two lines of 50% are active
- **THEN** the factor is 2.25 (GM 93c)
