## ADDED Requirements

### Requirement: Workbench brackets and skill-ups
The Workbench SHALL let the player pick any 10-level bracket from 10 to 90 (default: the character's own); the bracket's
skill requirement SHALL apply. A craft SHALL give a profession skill-up with the chance of a recipe whose colour is measured
from the bracket's required skill to the next bracket's (orange, yellow, green, grey).

#### Scenario: Lower bracket for skill
- WHEN a character with Blacksmithing 60 crafts in bracket 20 (needs 50)
- THEN the craft is orange and the skill rises (GM test 71)

#### Scenario: Grey bracket
- WHEN a character with Blacksmithing 100 crafts in bracket 10
- THEN the craft is grey and the skill does not rise (GM test 71)

#### Scenario: Above the character's level
- WHEN a level-25 character with the skill crafts in bracket 60
- THEN a bracket-60 blank is made (GM test 71)

### Requirement: Workbench costs grow with the bracket
A blue craft SHALL take 3 catalysts of its band and an epic 5 Grand Catalysts, and Salvaged Essence of
(per-quality amount x bracket / 10): green 0, blue 5, epic 15 (all in `Arpg.Workbench.*`).

#### Scenario: Blue at bracket 20
- WHEN a blue is crafted in bracket 20
- THEN 3 Lesser Catalysts and 10 Salvaged Essence are taken (GM test 71, unit test workbench_catalysts_and_essence_scale)

### Requirement: Crafted blanks disenchant
Workbench blanks SHALL be disenchantable.

#### Scenario: Disenchant table
- WHEN the disenchant data of a bracket-20 blue and a bracket-60 green blank is read
- THEN both have a disenchant loot table (GM test 71)
