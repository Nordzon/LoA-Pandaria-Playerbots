## ADDED Requirements

### Requirement: Shield Guard
A real player whose specialization is not a tank SHALL, while an unbroken shield is equipped and `Arpg.Shield.Enabled` is 1:
have `Arpg.Shield.BlockChance` % block chance plus the core's block auras and rating, also while casting; take no critical hits
from monsters (`Arpg.Shield.CritImmune`); and take `Arpg.Shield.MagicReductionPct` % less non-physical spell damage from
monsters. While `Arpg.Shield.Tanks` is 1, tanks SHALL get the critical-hit and magic parts but keep the core's block chance:
Protection with an unbroken shield equipped; Blood, Guardian, Brewmaster and a warlock in Dark Apotheosis without one. Bots
SHALL keep the core's rules unless `Arpg.Shield.Bots` is 1.

#### Scenario: Shield on
- WHEN a non-tank equips a shield
- THEN block chance is 25% on the character sheet and in fights, and monsters' crit chance against them is 0

#### Scenario: Casting
- WHEN that player is casting a spell
- THEN the block chance is still 25%

#### Scenario: Magic damage
- WHEN a monster's fire spell would hit that player for 1000
- THEN it hits for 900, and a physical ability for 1000 is not changed by this rule

#### Scenario: Shield off, or something else in the off hand
- WHEN the shield is taken off
- THEN crits, block and magic damage are the core's again

#### Scenario: Tank with a shield
- WHEN a Protection character wears a shield
- THEN monsters cannot crit them, a monster's fire spell of 1000 hits for 900, and their block chance is the core's

#### Scenario: Tank without a shield
- WHEN a Blood, Guardian or Brewmaster character, or a warlock in Dark Apotheosis, has no shield
- THEN monsters cannot crit them and a monster's fire spell of 1000 hits for 900
