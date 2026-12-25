## ADDED Requirements
### Requirement: Enhancement spell power follows the weapon
A character with Mental Quickness SHALL have a spell power percentage of attack power that rises with the final weapon damage of both hands (weapon damage % affixes included, the off hand at half weight) against the normal weapon of the level, within the configured strength and cap. By default it SHALL NOT fall below the stock value.

#### Scenario: A normal weapon
- **WHEN** the shaman wields the reference weapon of the level without weapon damage affixes
- **THEN** the percentage is the stock 65

#### Scenario: A weak weapon
- **WHEN** the shaman wields a weapon below the reference, with or without Cruel
- **THEN** the percentage is the stock 65, plus the whole Cruel share if there is one (GM 93b)

#### Scenario: Cruel
- **WHEN** weapon damage % rises by 50 at strength 100
- **THEN** the percentage, the spell power and the value sent to the client rise by about half (GM 93b)

#### Scenario: Switched off
- **WHEN** `Arpg.Shaman.WeaponScaling` is 0
- **THEN** the percentage is the stock 65 again within a few seconds

#### Scenario: Item procs
- **WHEN** a proc deals damage by the higher of attack power and spell power
- **THEN** it uses attack power for a character with this passive
