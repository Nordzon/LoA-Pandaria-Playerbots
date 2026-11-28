## ADDED Requirements
### Requirement: Caster and healer affixes
Items carrying Intellect SHALL be able to roll spell leech, Steady, heal shield and heal-proc affixes; heal procs SHALL trigger on
any heal the player casts, Steady SHALL reduce spell pushback and the damage taken per attacker beyond the first.

#### Scenario: Heal effects
- WHEN a character with heal shield, a fire heal proc and a frost nova heals itself next to three hostile monsters (procs forced)
- THEN it gains an absorb shield, its target takes fire damage and every monster near takes frost damage

#### Scenario: Steady against a pack
- WHEN three monsters hit a character with Steady 70 %
- THEN each hit is reduced and the Suppression aura shows 70

### Requirement: Leech by school
Vampiric SHALL leech only physical damage; of the Soul-Drinker SHALL leech spell damage including periodic ticks.

#### Scenario: Melee leech
- WHEN a character with Vampiric hits in melee
- THEN it is healed
