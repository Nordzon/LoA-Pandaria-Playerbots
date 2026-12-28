## ADDED Requirements
### Requirement: Malefic
Main-hand and off-hand items SHALL be able to roll Malefic, which raises the wearer's spell damage and healing by its percentage.
#### Scenario: Spells and heals
- WHEN a character with Malefic hits with a magic spell, a magic damage-over-time tick or a class heal
- THEN the amount is raised by the sum of the worn Malefic lines; physical abilities and weapon strikes are not
#### Scenario: Demons
- WHEN a pet of an Intellect build deals damage
- THEN it is raised too, physical attacks included; other builds' pets gain on magic damage only
#### Scenario: Intellect builds find it more often
- WHEN loot is rolled for an Intellect specialization
- THEN Malefic's weight is multiplied by `Arpg.Loot.MaleficCasterWeightPct`

### Requirement: Cruel on the off hand
Off-hand weapons, shields and held items SHALL be able to roll Cruel.
#### Scenario: Shield with Cruel (Enhancement)
- WHEN an Enhancement shaman wears a shield
- THEN the main weapon's Cruel counts once, and a Cruel line on the shield counts like any other
