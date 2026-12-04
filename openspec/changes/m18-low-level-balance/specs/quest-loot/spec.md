## MODIFIED Requirements

### Requirement: Early quest rewards
Quest reward blanks and quest chain rewards SHALL roll the most affixes for their quality only from player level
`Arpg.Quest.FullAffixLevel` (60), a normal affix roll below it; a blue quest chain reward SHALL be green below player level
`Arpg.Quest.ChainBlueLevel` (20). Superunique and Champion drops at level 1 SHALL be 95/4/1 and 98/2/0 (green/blue/Unique %).

#### Scenario: Chain end at level 15
- WHEN a level 15 character hands in the last quest of an Elwynn chain
- THEN the chain reward is a green blank

#### Scenario: Quest reward at level 25
- WHEN a level 25 character gets a green quest reward
- THEN its blank rolls a normal number of affixes, not always the most
