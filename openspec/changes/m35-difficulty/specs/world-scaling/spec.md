## ADDED Requirements

### Requirement: Personal difficulty
Each character SHALL have a difficulty 0..`Arpg.Difficulty.MaxLevel` (5), saved per character. Open-world monsters near
real players SHALL scale to the average level of those players plus their average difficulty (rounded) minus the
monster's own "below" value, never more than `Arpg.Difficulty.MaxAbove` (5) levels above that average level, never above
the zone cap or the server cap, and never lowered.

#### Scenario: Difficulty 5 at level 40
- WHEN a level 40 player with difficulty 5 stands near a level 35 monster
- THEN the monster scales to a level between 44 and 45 (40 + 5 - below, at most 45)

#### Scenario: Difficulty 0 is today
- WHEN a player with difficulty 0 stands near a monster
- THEN the monster scales exactly as before this change

### Requirement: Difficulty XP
When a player with difficulty > 0 kills a monster above their level, the kill XP SHALL be the core's XP divided by the
core's level bonus, times the monster's base-health ratio (its level / the player's level, at least 1), times
(1 + `Arpg.Difficulty.XpPremiumPct` % x difficulty).

#### Scenario: Higher monster pays its health
- WHEN a difficulty 3 player kills a monster 3 levels above them
- THEN the event recorder shows `kill_xp_difficulty` with mult = health ratio / 1.15 x 1.15

### Requirement: Monster tier at the max level
A max-level character SHALL choose a tier 0..min(`TierMax`, Paragon / `TierParagonStep`). Open-world monsters near
real players SHALL get health x (1 + `TierHealthPct` % x tier) and damage x (1 + `TierDamagePct` % x tier), with tier the
average of those players' tiers (below the max level counts 0); kill XP and Paragon XP x (1 + `TierXpPct` % x tier) and
magic find + `TierMagicFindPct` % x tier for the player.

#### Scenario: Tier 2
- WHEN a level 90 Paragon 10 player sets tier 2 and a monster near them scales
- THEN its health is 1.5x and damage 1.3x the untiered value and the scale event shows `dtier=2`

#### Scenario: Locked tier
- WHEN a Paragon 7 player asks for tier 2
- THEN the command refuses with `tier locked` (max 1)

## MODIFIED Requirements

### Requirement: Several real players
A monster near several real players SHALL follow their **average** level (rounded), not the highest.

#### Scenario: Two players
- WHEN players of level 30 and 40 stand near a monster
- THEN it scales from level 35
