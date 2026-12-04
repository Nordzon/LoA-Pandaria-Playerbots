## MODIFIED Requirements

### Requirement: Superunique ground skill damage
A Superunique ground skill's hit (big: `Arpg.Mechanic.HitPct` percent of current health, small: `Arpg.Mechanic.SmallHitPct`
percent of maximum health) SHALL be multiplied by the product of the target's damage-taken-percent effects that cover
physical damage when `Arpg.Mechanic.Reduction` is 1; a big skill SHALL leave at least 1 health.

#### Scenario: Two defensive effects
- WHEN a character with 1000 health and two -20% damage-taken effects is hit by a big ground skill
- THEN it takes 576 damage

#### Scenario: No defensive effects
- WHEN a character with 1000 health and no such effect is hit by a big ground skill
- THEN it takes 900 damage
