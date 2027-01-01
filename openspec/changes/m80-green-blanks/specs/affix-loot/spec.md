## ADDED Requirements
### Requirement: Green blanks at every level
Every slot, item type and 10-level bracket with a blue blank SHALL also have a green one, and a quest reward SHALL NOT be swapped for a blank of a lower item level.
#### Scenario: Borean Tundra
- WHEN a level 72 character takes the green Benevolent Hood (item level 138)
- THEN it becomes a green hood of item level 182, not one of 63
#### Scenario: Blank would be worse
- WHEN a level 70 character takes it (its green blank is item level 114)
- THEN the reward stays the item it is and gets affixes
