## ADDED Requirements
### Requirement: Recipes without a tool
Recipes of the professions in `Arpg.Profession.NoToolSkills` SHALL need no tool in the bags.
#### Scenario: Blacksmithing without a hammer
- WHEN a character without a Blacksmith Hammer opens a Blacksmithing recipe next to an anvil with the materials
- THEN the recipe lists no hammer and can be crafted
#### Scenario: Other crafting professions
- WHEN a character without tools opens an Alchemy, Engineering, Enchanting, Jewelcrafting or Inscription recipe with the materials
- THEN the recipe lists no tool and can be crafted
