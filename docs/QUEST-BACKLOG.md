# Quest backlog: the hard ones

Quests that a normal quest pass (skill `fix-quests`) **skips**, because they need a real script, a new system or research.
Each one stays here until it is fixed. When you take one on, move it to the change that fixes it and mark it **fixed** with the date.
`fix-quests` reads this file: anything listed here is not researched again unless the "Next step" has new information.
Open items are also counted as "broken" in `docs/PANDARIA-QUEST-AUDIT.md`. That is expected.

Status: **parked** (not started) · **research** (someone is finding out how it works) · **change** (has its own change folder) · **fixed**

## Groups (one change each, when their turn comes)

### Sunsong Ranch farm (needs a farm system) - parked, owner asked: q5-sunsong-farm?
The core has no Sunsong Ranch farm: no plots, no planting, growing or harvest. Every quest below gives credit for a crop the
player grows on the farm ("<Crop> Credit" monsters, "Harvest <Crop> Credit" spells).
Next step: design `q5-sunsong-farm` (plots as gameobjects, plant/grow/harvest cycle, which crop gives which credit).

| Quest | Title | What is missing |
| --- | --- | --- |
| 31669-31675 | Tillers crop intro (Cabbage Test, Dangling Carrot, Scallions, Pumpkin, Leeks, Pink / White Turnip) | crop credit 65479-65485 |
| 31941, 31942 | Squash Those Foul Odors, It's Melon Time | crop credit 66735, 66736 |
| 31945, 31946, 31947, 31949, 30527 | Tillers votes (Gina, Mung-Mung, Fung, Nana, Haohan) | harvest credit 66906-66910 |
| 32642, 32643, 32646-32650, 32653, 32657-32659, 32942-32945 | Work Orders (factions) | crop + harvest credits 65479-65485, 66906-66910, 70180, 70190, 70192 |

### Challenger's Ring, Shado-Pan Garrison (needs duels) - research
| Quest | Title | What is missing |
| --- | --- | --- |
| 31127 | The Challenger's Ring: Chao the Voice | challenge spell 123282 -> credit 63126, defeat credit 63127 |
| 31128 | The Challenger's Ring: Lao-Chin the Iron Belly | challenge spell 123342 -> credit 63133 |
| 31220 | The Challenger's Ring: Hawkmaster Nurong | challenge spell 125884 -> credit 64462, defeat credit 64463 |
| 31221 | The Challenger's Ring: Tenwu of the Red Smoke | challenge spell 125938 -> credit 64495 |

Next step: each challenger exists as about 12 unscripted variants at the garrison. Find out which variant fights in the ring
(TrinityCore C++ / sniffs / Wowhead comments), then script it: challenge (gossip or spell), turn hostile, credit when defeated.

## Single quests

| Quest | Title | Status | Why it is hard / next step |
| --- | --- | --- | --- |
| 30800 | Stealing Their Thunder King | parked | object 211968 (Top Fragment of Lei Shen's Tablet) has no spawn. Wowhead only has dungeon-floor pins, which the pin tool can't convert. Next: read the coordinates from a floor map or a TrinityCore spawn. |
| 31022 | Kypari Zar | parked | credit 63286 / 63287 (altar, defense event) are not spawned. Next: find out what the event is (Wowhead guide) and script it. |
| 33161 | A Timeless Tour | parked | 5 "explore" credits 73574-73579 not spawned. They are probably area triggers or invisible bunnies. Next: check the TDB `areatrigger_*` tables; if they are bunnies, spawn them with a SmartAI LOS credit. |
| 30240, 30242 | Survival Ring: Flame / Blades | parked | credit spells 112877 / 127387 have no source (an arena event). Next: research the event. |
| 31291 | Uncovering the Past | parked | 36 artifact spells give credit 64198, none with a source. Probably archaeology finds. Next: check whether our archaeology fires those spells. |

## Fixed
(move rows here with the date and the change that fixed them)
