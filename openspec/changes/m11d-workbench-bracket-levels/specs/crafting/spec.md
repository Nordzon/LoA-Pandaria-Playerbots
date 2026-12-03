## ADDED Requirements

### Requirement: Workbench brackets make items of their own level
A Workbench craft in bracket B SHALL give a blank base whose item level is the normal one for that bracket (the highest
original item level of the same armour / weapon type and quality in bracket B, e.g. 10-15 at Level 10, 25 at Level 20,
115 at Level 70, 463+ at Level 90) and SHALL NOT give an item of a higher bracket; where no such item exists the option
SHALL show as not makeable in that bracket.

#### Scenario: Low-level helm (manual check AR)
- WHEN a leatherworker crafts a green Leather Helm on the Level 10 bracket
- THEN the helm has item level 15 and requires level 1

#### Scenario: Plate below 40
- WHEN a blacksmith opens the Level 10 bracket
- THEN the plate options show "not in this bracket"
