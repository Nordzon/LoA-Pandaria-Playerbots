# crafting Specification

## Purpose
TBD - created by archiving change m6-custom-items. Update Purpose after archive.

## Requirements

### Requirement: Catalysts are used only where the player chooses
Normal profession recipes SHALL NOT consume a catalyst from the bags unless `Arpg.Catalyst.AutoUse` is 1 (default 0).
Catalysts SHALL be spent by the Workbench (blue / epic) and by Imbue.

#### Scenario: A recipe with a catalyst in the bags
- WHEN a character crafts a recipe with a Lesser Catalyst in the bags and AutoUse is 0
- THEN the catalyst stays in the bags and the roll gets no catalyst bonus (GM test 28)

#### Scenario: AutoUse on
- WHEN AutoUse is 1 and the character crafts the same recipe
- THEN the catalyst is used up (GM test 28)

### Requirement: Salvage turns affixed items into essences
The companion's Salvage option SHALL destroy the listed affixed items (not equipped, not protected) after a confirmation and
SHALL give essences by affix count; essences SHALL buy catalysts in the same dialogue at 30 / 90 / 270 essences (Lesser /
Greater / Grand) by default, and blank bases at 15 / 45 / 135 (green / blue / epic).

#### Scenario: Salvage two items
- WHEN a character salvages a 2-affix and a 3-affix item
- THEN both items are gone and 5 essences are added

#### Scenario: Not enough essences for a Grand Catalyst
- WHEN a character with fewer than 270 essences buys a Grand Catalyst
- THEN it is refused with "need 270" (GM test 29)

### Requirement: Workbench crafts blank bases at the character's bracket
The companion's Professions > <profession> > Workbench SHALL offer the profession's blank bases (its slots and armour /
weapon types, `arpg_workbench`) at the character's 10-level bracket (10..90). Green and blue SHALL be makeable at every
bracket, epic from bracket 60. A bracket SHALL need a profession skill (1, 50, 125, 175, 225, 300, 350, 425, 525). Costs SHALL
be the bracket's material for the profession's family (`arpg_workbench_mat`) times 6 (green), 18 (blue, + a catalyst by
bracket) or 48..90 (epic, linear 8x at 60 to 15x at 90, + a Grand Catalyst), plus gold (`Arpg.Workbench.*`). The result
SHALL be the blank rolled with the most affixes for its quality.

#### Scenario: Refusals
- WHEN the skill is below the bracket's, or the materials / catalyst are missing, or an epic is asked below 60
- THEN nothing is taken and the reason is shown (GM test 71)

#### Scenario: Green and blue craft
- WHEN a level-25 Blacksmith with 60 skill crafts Mail Chest green, then blue with a Lesser Catalyst
- THEN 6 Bronze Bars + 1g, then 18 bars + the catalyst + 3g are taken and a rolled blank is given each time (GM test 71)

#### Scenario: Epic curve
- WHEN the character is level 60
- THEN the epic costs 48 Fel Iron Bars + a Grand Catalyst (GM test 71; curve in unit test `workbench_rules`)

### Requirement: Enchanting Imbue changes one affix line
Companion > Professions > Enchanting > Imbue SHALL open a window over the affixed items in the bags (not equipped, not
Uniques). With enough Enchanting skill and the costs it SHALL: reroll a line into another allowed affix of the same kind and
tier (skill `Arpg.Imbue.RerollSkill` 150, `RerollEssences` 5 essences + a Lesser Catalyst); raise a line one tier up to the
character level's highest tier (skill 300, a Greater Catalyst); add an affix the item allows and doesn't already clash with
to a free line, at the level's highest tier (skill 450, a Grand Catalyst). All other lines SHALL keep their exact values and
the item keeps its name. A refused action SHALL take nothing.

#### Scenario: Reroll
- WHEN Enchanting is 150 and the character has 5 essences and a Lesser Catalyst
- THEN line 0 becomes another affix at the same tier, the item keeps 2 lines, the costs are used up (GM test 72)

#### Scenario: Raise capped by level
- WHEN a T1 line is raised at level 10, THEN it is refused (T1 is the cap); at level 90 it becomes T2 (GM test 72)

#### Scenario: Add to a free line only
- WHEN an item with 2 of 3 lines gets an affix added, THEN it has 3 lines at the level's top tier; a second add is refused
  and the Grand Catalyst is kept (GM test 72)

### Requirement: Profession supplies from the companion
The companion's profession menu SHALL sell the reagents base-game vendors sell for that profession's recipes
(`arpg_supply_shop`, paged vendor lists).

#### Scenario: Supplies listed
- WHEN the companion describes Alchemy's shop, THEN it reports supplies > 0; Mining reports none (GM test 64)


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

### Requirement: Fast profession crafting
A profession spell that makes or changes items (listed under a primary or secondary profession) SHALL cast in
`Arpg.Craft.CastMs` milliseconds when its own cast time is longer; -1 SHALL keep the normal cast times. Other spells SHALL keep
their cast time.

#### Scenario: smelting
- WHEN a character casts Smelt Copper (1.5 s) with Arpg.Craft.CastMs 50
- THEN the cast takes 50 ms (GM test 92; owner confirmed 2026-12-11: "smelting works, way faster now")

#### Scenario: not a profession spell
- WHEN a character casts Frostbolt or Hearthstone
- THEN the cast time is unchanged

#### Scenario: switched off
- WHEN Arpg.Craft.CastMs is -1
- THEN Smelt Copper takes 1.5 s again
