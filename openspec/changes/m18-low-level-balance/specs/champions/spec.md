## MODIFIED Requirements

### Requirement: Superunique ground skills
Every Superunique SHALL have four ground skills with four different shapes: two big ones (as before: 90% of current health,
one interruptible and one not) and two small ones (`Arpg.Mechanic.SmallCastMs` cast, always interruptible, a hit of
`Arpg.Mechanic.SmallHitPct` percent of maximum health). It SHALL cast them in the cycle small A, big A, small B, big B, each
`Arpg.Mechanic.EveryMinMs`-`EveryMaxMs` after the previous one went off, the first `FirstMinMs`-`FirstMaxMs` into the fight.

#### Scenario: Small skill lands
- WHEN a Superunique's small skill completes on a level 30 character with 3000 maximum health
- THEN the character takes 1500 damage

#### Scenario: Small skill interrupted
- WHEN the character kicks the Superunique during a small skill's 2 s cast
- THEN the markers vanish and nobody is hit

## ADDED Requirements

### Requirement: Superunique crowd-control resistance
Crowd control on a Superunique (stun, fear, root, snare, confuse, silence, interrupt lockout) SHALL last
`Arpg.Superunique.CcReduction` percent shorter: the first one 70%, the second 90%, the third and later 99%, counting all
players together; after `Arpg.Superunique.CcWindowMs` without crowd control it SHALL start again at the first step. An
interrupt SHALL always stop the cast.

#### Scenario: Three stuns in a row
- WHEN three players each Hammer of Justice (6 s) the same Superunique within a few seconds
- THEN the stuns last 1.8 s, 0.6 s and 0.06 s

#### Scenario: Reset
- WHEN the next stun comes 10 seconds after the last crowd control
- THEN it lasts 1.8 s again
