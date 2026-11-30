# m12-drop-tables

## Why
Owner 2026-11-30 (queued after crafting): Champion / Superunique drops by level, "interpolated with fractional rates",
and "remove the bad-luck counter":

| Kind | Level 1 | Level 50 | Level 90 |
| --- | --- | --- | --- |
| Superunique (green / blue / Unique) | 90 / 9 / 1 | 80 / 15 / 5 | 70 / 20 / 10 |
| Champion (green / blue / Unique) | 95 / 5 / 0 | 90 / 9 / 1 | 80 / 15 / 5 |

## Scope
- Every kill rolls ONE item from the table at the killer's level (linear between the points, fractional %): a green, a
  blue, or a Unique (on a base of its slot, as before; a Superunique gives its own Unique, a Champion a random one).
  Replaces the Champion floor (green + 25% blue) and the Superunique floor (guaranteed blue + Unique ladder 10% + 5%/miss).
- No bad-luck counter for Superuniques (boss ladders and crafting pity are unchanged).
- Numbers: `Arpg.Champion.DropTable`, `Arpg.Superunique.DropTable` ("level:green/blue/unique, ..."). Removed:
  `Arpg.Champion.LootBlueChance`, `Arpg.Superunique.UniqueChance / UniqueBadLuckStep / SharedBadLuck`.
- Personal loot (m8): every real player of the group nearby rolls their own.
- Core/DropTable + unit tests; GM tests 30, 31, 33, 34, 55 force outcomes with a one-point table.

## Interpretation (to confirm with the owner)
The three numbers add to 100, so they are read as one item per kill whose quality is drawn from them, not as extra drops on
top of the old floors. Champion catalysts / Superunique catalysts, orbs, Champion +1 affix tier are unchanged.
