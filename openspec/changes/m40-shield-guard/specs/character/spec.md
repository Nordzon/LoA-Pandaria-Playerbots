## ADDED Requirements

### Requirement: Shield Guard
A real player whose specialization is not a tank SHALL, while an unbroken shield is equipped and `Arpg.Shield.Enabled` is 1:
have `Arpg.Shield.BlockChance` % block chance plus the core's block auras and rating, also while casting; take no critical hits
from monsters (`Arpg.Shield.CritImmune`); and take `Arpg.Shield.MagicReductionPct` % less non-physical spell damage from
monsters. Tank specializations, and bots unless `Arpg.Shield.Bots` is 1, SHALL keep the core's rules.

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

#### Scenario: Tank
- WHEN a Protection, Blood, Guardian or Brewmaster character wears a shield
- THEN nothing changes for them
