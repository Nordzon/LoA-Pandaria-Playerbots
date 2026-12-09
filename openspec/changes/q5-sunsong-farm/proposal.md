# q5-sunsong-farm

## Why
Owner 2026-12-09: "yes, start q5-sunsong-farm". The Tillers' farm at Sunsong Ranch (Valley of the Four Winds) is not in the
core: no plots are spawned, and every farm spell (Till Soil, Plant <crop>, Harvest <crop>) is an empty script effect. About 33
quests depend on it (docs/QUEST-BACKLOG.md "Sunsong Ranch farm"): the Learn and Grow tutorial, the seven crop quests
31669-31675 + 31941-31943, the Tillers votes, Weed War, A Second Hand and the 16 faction Work Orders.

## Scope
- **Plots:** up to 16 plots at the 16 placeholder anchors already in the world (General Purpose Bunny 55626, area 6039
  Sunsong Ranch). Each character has their own farm. The plots are summoned for the character while they are on the ranch and
  show the state saved for them.
- **Cycle per plot:** Untilled Soil -> (Till) Tilled Soil -> (Plant seeds) Growing <crop> -> after the grow time:
  Ripe <crop>, Plump <crop> (better yield), or a problem state (Parched, Infested, Wiggling, Alluring, Smothered, Wild, Runty,
  Tangled) that has to be fixed first -> (Harvest) produce + credit -> Tilled Soil again.
- **Credits:** planting gives "<Crop> Credit" (65479-65485, 66735-66737); the existing harvest spells already give
  "Harvest <Crop> Credit", the produce loot and the Work Order quest. EZ-Gro tutorial credits for Learn and Grow II-IV.
- **Unlocks:** the number of plots grows with Tillers quests, from a table (`arpg_farm_unlock`: quest -> plots).
- **Weeds:** Weed War (30052) weeds on the plots, stepping on / pulling them gives 57358 / 59524.
- Numbers (grow time, problem chance, yields, plot counts) in `arpg.conf` / SQL, never in code.

## Out of scope (later changes if wanted)
- The other farm extras: Unstable Portal Shards, trees, Songbell / Enigma / special seeds, the Master Plow, the seed vendor
  bags that sow 4 plots at once (they can come later as extra rows in the crop table).
- The Tillers friendship / gifts system and rebuilding the farmhouse.

## Risks
- Per-character plots are summons: a second human on the ranch would see the other's plots too (single-player server: fine).
- The client shows the crop creatures by their template display; no client patch is expected.
