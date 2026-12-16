# m34-kill-xp: Champions and Superuniques give more kill XP

## Why
Owner 2026-12-16: the core treats a Superunique as a plain elite (2x XP, ~2.3x a normal mob with its +3 levels) and a
Champion as a normal mob (~1.1x), although they have 6x / 3x the health. Per second of fighting they paid worse than trash.

## What
- `Arpg.Champion.XpMult` (2) and `Arpg.Superunique.XpMult` (5): the core's kill XP times this (FormulaScript
  `OnGainCalculation`, no upstream touch). At 87 in Pandaria: Superunique ~88k (11.5x a normal mob), Champion ~16.8k (~2.2x).
- Paragon XP and XP affixes build on the multiplied number. Rested XP doubles it as usual.

## Out of scope
Quest XP, dungeon elites, Champion minions (plain creatures).
