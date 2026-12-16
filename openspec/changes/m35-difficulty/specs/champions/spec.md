## ADDED Requirements

### Requirement: Champion modes
Each character SHALL choose a Champion mode: normal, fewer or duel (`Arpg.Difficulty.ChampionModes`). A camp square SHALL
use the mode of the real players near (average, rounded) for its size; the Champion made there SHALL take that mode's
minions, health, damage, extra affixes and XP multiplier, and drop the mode's item count to each player share:
normal 1 item, fewer 1-2, duel 2 (never more than 2).

#### Scenario: Duel Champion
- WHEN a player in duel mode gets a Champion made
- THEN it has no minions, 3x the band health, 1.33x the band damage, and its kill drops 2 items

#### Scenario: Normal mode is today
- WHEN a player in normal mode gets a Champion made
- THEN it has the band's minions, health and damage and drops 1 item

### Requirement: Difficulty raises Champions and Superuniques
Champions and Superuniques SHALL spawn at the band offset plus the average difficulty of the real players near, at most
`Arpg.Difficulty.MaxAbove` (5) levels above their average level.

#### Scenario: Superunique cap
- WHEN a level 40 player with difficulty 5 meets a new Superunique (band +3)
- THEN it is level 45, not 48
