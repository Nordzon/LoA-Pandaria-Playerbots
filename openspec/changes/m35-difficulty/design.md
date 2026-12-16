# m35-difficulty design

## Pure logic (`Core/Difficulty`, unit-tested)
- `ScaledLevel(s, creatureLevel, playerLevel, seed, difficulty)`: target = player + offset + difficulty - below, at most
  player + offset + `maxAbove` (0 = no cap), then the old clamp / upward-only rule.
- `Core::MonsterLevel(band, level, max, difficulty, maxAbove)` for Champions / Superuniques: band offset + difficulty,
  capped at maxAbove.
- `DifficultyXpMult(hpRatio, levelDiff, difficulty, premiumPct)`: 1 when difficulty <= 0; else
  max(1, hpRatio) / coreLevelFactor(levelDiff) x (1 + premium x difficulty), coreLevelFactor = (20 + min(diff, 4)) / 20.
- `TierCap(paragon, step, max)`, `TierMult(tier, pct)`, `AverageRounded(values)`.
- `ChampionModeDef` parsed from `Arpg.Difficulty.ChampionModes`
  ("campSize:minionsMin:minionsMax:health:damage:affixBonus:xp:itemsMin:itemsMax", one per mode; minions -1 = band).
- `CampKey(..., mode)`: mode in bits 61-62 so squares of different sizes never share a camp.

## Game side
- `Character/Difficulty.{h,cpp}`: cache guid -> {difficulty, champions, tier}, loaded at login, saved on change;
  `Near(WorldObject* at, Player* anchor)` -> averages over real players within `Arpg.Scale.Radius` of `at` (anchor always
  counts): level, difficulty, champion mode, tier (a player below the max level counts tier 0).
- `WorldScaling` tick: level + difficulty from `Near`; tier health / damage multiply the scaling mods (entry keeps
  `tierHealth`, `tierDamage`, `diffTier` for change detection and XP).
- Champions / Superuniques: level and tier from `Near`; Champion mode stored in `ChampionInfo` (minions, health, damage,
  affixes, XP, items).
- XP: the m34 FormulaScript gets the difficulty factor (all kills) and the tier factor (monster's tier).
  Health ratio from `CreatureBaseStats::GenerateHealth` at both levels.
- Magic find: `AffixRoller` adds tier x `TierMagicFindPct`.
