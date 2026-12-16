## ADDED Requirements

### Requirement: Difficulty raises magic find, gold and Champion loot
Each difficulty level d in effect for the player (open world: personal slider; 5-man dungeon: the dungeon's fixed difficulty)
SHALL add `Arpg.Difficulty.RewardMagicFindPct` (10) % magic find and `RewardGoldFindPct` (10) % gold find, move
`RewardQualityShift` (2) points from green to blue on Champion / Superunique items and multiply their Unique chance by
1 + `RewardUniquePct` (10) % x d. Champion modes SHALL add `Arpg.Difficulty.ChampionModeRewards` on Champion kills only
(normal 0, fewer 25/25/5/25, duel 50/50/10/50).

#### Scenario: Gold at +2
- WHEN a difficulty-2 player loots gold from an ordinary monster
- THEN the gold find event shows difficulty_pct=20 and mode_pct=0

#### Scenario: Champion in fewer mode at +2
- WHEN a difficulty-2 player in "fewer" mode kills a Champion
- THEN its items roll with 9 quality points shifted and Unique x1.5

### Requirement: Extra magic item on ordinary kills
An ordinary kill that gives XP (not a Champion, Superunique, critter or boss) SHALL give each player share a chance of
`RewardBonusItemPct` (1) % x d of one more green / blue item from the Champion table with that player's boost.

#### Scenario: Forced bonus item
- WHEN `RewardBonusItemPct` is 50 and a difficulty-2 player kills a monster
- THEN the corpse holds one more magic item and "difficulty bonus item kind=kill difficulty=2" is recorded

#### Scenario: Champion kill
- WHEN the same player kills a Champion
- THEN no difficulty bonus item is added (Champion loot is boosted instead)
