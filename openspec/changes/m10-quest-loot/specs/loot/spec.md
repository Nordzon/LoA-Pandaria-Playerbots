## ADDED Requirements
### Requirement: Quest rewards at the player's level
A green, blue or epic gear item received as a quest reward SHALL be replaced in the bags by its blank (same slot, item type,
quality and main stat) at or below the player's level, which rolls the most affixes for its quality.

#### Scenario: Green chest reward
- WHEN a level-25 Warrior receives Runed Copper Breastplate (green mail, Strength) as a quest reward
- THEN a green mail Strength blank with required level <= 25 is in the bags (GM test 70)

### Requirement: Down-scaled blues and epics
Every slot/type/10-level bracket with a green or blue base but no real blue or epic SHALL have blue/epic blank bases derived
from it; existing blank ids SHALL NOT change.

#### Scenario: Low-level epic
- WHEN an epic plate chest drops for a level-25 Warrior with the spec pass on
- THEN it becomes an epic mail Strength blank with required level <= 25 (GM test 70)

## MODIFIED Requirements
### Requirement: Spec-weighted drops
The "as dropped" share SHALL keep only the class's armour type; other armour goes through the class pass.

#### Scenario: Plate for a Monk
- WHEN a plate piece falls in the as-dropped share for a Monk
- THEN it is swapped to leather of a Monk main stat (manual check)
