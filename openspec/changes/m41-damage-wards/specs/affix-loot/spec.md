## ADDED Requirements

### Requirement: Damage ward suffixes
Shields, rings and necks SHALL be able to roll "of the Bulwark" (less physical damage taken) and "of Spellbane" (less non-physical
damage taken): at most 10% on a shield and 5% on a ring or neck at every tier, Ascended included. Lines of all worn items SHALL add
up. No other slot SHALL roll them.

#### Scenario: Ranges
- WHEN a level 90 character adds "of the Bulwark" to a shield and to a neck
- THEN the shield's line is 8-10% and the neck's 4-5%

#### Scenario: Not a shield
- WHEN the off-hand item is a held book or orb
- THEN neither suffix can be put on it

#### Scenario: Damage kinds
- WHEN a character has 10% physical and 5% magic reduction and takes 1000 melee, 1000 from a physical ability and 1000 fire
- THEN they take 900, 900 and 950

#### Scenario: Self damage and heals
- WHEN the character damages themselves, or a heal over time ticks on them
- THEN the amount is not changed
