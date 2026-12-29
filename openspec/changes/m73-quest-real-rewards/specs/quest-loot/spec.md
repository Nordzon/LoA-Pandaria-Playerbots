## ADDED Requirements
### Requirement: Real quest rewards
A blue or epic gear reward that is not outlevelled SHALL stay the item the quest offered and roll our affixes on top.
#### Scenario: Near the player's level
- WHEN a level 69 character receives a blue wand of item level 103 (blank: 115)
- THEN the wand keeps its own stats and gets the most affixes for a blue
#### Scenario: Outlevelled
- WHEN a level 90 character receives the same wand
- THEN it becomes the blue blank wand of that level
