## MODIFIED Requirements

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
