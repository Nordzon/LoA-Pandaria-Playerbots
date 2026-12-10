# m24b-superunique-drops

## Why
Owner 2026-12-10: "have overland Superuniques roll 3 equipment drops on death. With the current 1 equipment they feel
slightly like a waste of time as you can just grind a lot of Champions with AoE classes."

## Scope
- `Arpg.Superunique.DropCount` (default 3, 1-10): equipment rolls per player share on `Arpg.Superunique.DropTable`.
- At most one Unique per share (the pending Unique is one per player and kill): once a roll gave the Unique, the later rolls
  use the same table with the Unique share moved to blue.
- Champions stay at one drop.

## Out of scope
Dungeon bosses, Champion drop counts, the drop table rates.
