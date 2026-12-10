## ADDED Requirements

### Requirement: Jewelcrafters craft exotic gems at the Workbench
A Jewelcrafter SHALL craft an exotic gem of any exotic effect at the Workbench for base materials and gold of the bracket
(no catalysts, no rare drops). The gem's rank SHALL follow the bracket and its chance and damage SHALL roll in that rank's
windows. Exotic gems SHALL be prismatic and Unique-Equipped per effect; socketed, the gem's effect SHALL count like an affix.

#### Scenario: Craft and socket
- WHEN a level 90 Jewelcrafter crafts a Blazing gem and sockets it into a worn item
- THEN the gem's chance is 70-80% and the fire nova proc is active on the character (GM test)

#### Scenario: Unique-Equipped
- WHEN a second Blazing gem is socketed into another worn item
- THEN it is refused (GM test)

### Requirement: Enchanters apply exotic enchants at the Workbench
An Enchanter SHALL apply an exotic enchant to an item at the Workbench for base materials and gold of the bracket, rolled
like a gem, on the slots the effect allows (weapons: hit / spell / DoT procs; off-hand and shield: when-struck; gloves and
bracers: heal procs; other exotics: their affix slots). A new exotic enchant SHALL replace the old one.

#### Scenario: Enchant a weapon
- WHEN an Enchanter applies a Venomous enchant to a weapon
- THEN the poison proc is active while the weapon is worn and the weapon's permanent enchant line shows it (GM test)

#### Scenario: Wrong slot
- WHEN the Enchanter tries a heal proc enchant on a weapon
- THEN it is refused with "not on this slot" (GM test)
