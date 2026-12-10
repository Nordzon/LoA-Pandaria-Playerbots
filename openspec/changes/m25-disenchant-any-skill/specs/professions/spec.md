## ADDED Requirements

### Requirement: Disenchant at any skill
The server SHALL let a character with the Enchanting profession disenchant any disenchantable item whatever its skill
requirement (`Arpg.Disenchant.AnySkill`), and below the requirement SHALL give the loot of the best disenchant row of the
item's class the character's skill allows (the item's quality first, then lower down to green).

#### Scenario: Low skill, high item
- WHEN a character with Enchanting 1 disenchants a level-34 green armor piece
- THEN the cast is allowed and the loot is the green-armor loot for skill 1 instead of the item's own (GM 89)

#### Scenario: Skill high enough
- WHEN the character's skill meets the item's requirement
- THEN the item's own disenchant loot is used (GM 89)

### Requirement: Disenchant always teaches
Every disenchant SHALL give the crafting skill-up chance of an orange recipe (`Arpg.Disenchant.AlwaysSkillUp`), up to the
character's trained Enchanting cap.

#### Scenario: Skill-up at any skill
- WHEN a character disenchants any item
- THEN the Disenchant skill range is orange (yellow = grey = 10000, GM 89) and the skill goes up by SkillGain.Crafting
