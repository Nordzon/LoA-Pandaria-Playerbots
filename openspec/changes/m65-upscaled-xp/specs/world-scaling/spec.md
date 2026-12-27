## ADDED Requirements

### Requirement: Scaled monsters pay the XP of their level
A monster scaled past its continent's levels SHALL give the same base kill XP as one of that level on the continent made for it.

#### Scenario: Eastern Plaguelands at 64
- **WHEN** a level 64 character kills a level 64 monster in the old world
- **THEN** the base XP is that of Outland, 555 instead of 365 (test 30b)

#### Scenario: Zones at their own level
- **WHEN** monster and player are within the continent's levels
- **THEN** the XP is unchanged (test 30b)
