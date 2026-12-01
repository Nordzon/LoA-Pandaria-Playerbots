# gathering

## Requirements

### Requirement: Gathering gives a taste of the next tier
A real player's gather or skinning loot holding a material listed in `arpg_gather_next_tier` SHALL also hold 1-4
(`Arpg.Gather.NextTierMin/Max`) of that material's next tier once the character's level reaches the row's `min_level`;
only one tier up.

#### Scenario: Copper at level 25
- WHEN a level-25 character's loot holds Copper Ore
- THEN it also holds 1-4 Tin Ore (GM test 68)

#### Scenario: Not yet
- WHEN a level-15 character's loot holds Copper Ore, or a level-25 character's loot holds Tin Ore (iron from 30)
- THEN nothing is added (GM test 68, unit test gather_next_tier_from_its_level_only)
