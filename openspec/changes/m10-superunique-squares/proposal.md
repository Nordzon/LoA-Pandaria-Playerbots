# m10-superunique-squares

## Why
Owner 2026-11-29: "superuniques are too sparse in large zones. Can we do something similar to champions, but increase the
square feet on which superuniques spawn?" Up to 3 per zone at the rares' own few spots leaves most of a big zone empty.
Same day: "mob scaling will be +1 to -4 of player level" and "reduce the aggro range for mobs + call help range with about
40% as some zones are pretty swarmy".

## Scope
- Superunique squares: one Superunique per 400-yd square a real player stands in, on top of the per-zone ones.
- Trash levels: player +1 .. -4 (`Arpg.Scale.LevelBelowMin` may be negative).
- Aggro radius x0.6, family assistance radius 10 -> 6, flee assistance 30 -> 18 (worldserver.conf via write-confs.ps1).

## Out of scope
- Scripted "call for help" actions in SmartAI (their own radius) and linked packs (creature formations) are unchanged.
