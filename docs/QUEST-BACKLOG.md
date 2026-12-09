# Quest backlog: the hard ones

Quests that a normal quest pass (skill `fix-quests`) **skips**, because they need a real script, a new system or research.
Each one stays here until it is fixed. When you take one on, move it to the change that fixes it and mark it **fixed** with the date.
`fix-quests` reads this file: anything listed here is not researched again unless the "Next step" has new information.
Open items are also counted as "broken" in `docs/PANDARIA-QUEST-AUDIT.md`. That is expected.

Status: **parked** (not started) · **research** (someone is finding out how it works) · **change** (has its own change folder) · **fixed**

## Groups (one change each, when their turn comes)

### Sunsong Ranch farm (needs a farm system) - change q5-sunsong-farm (started 2026-12-09)
The core has no Sunsong Ranch farm: no plots, no planting, growing or harvest. Every quest below gives credit for a crop the
player grows on the farm ("<Crop> Credit" monsters, "Harvest <Crop> Credit" spells).
Next step: design `q5-sunsong-farm` (plots as gameobjects, plant/grow/harvest cycle, which crop gives which credit).

| Quest | Title | What is missing |
| --- | --- | --- |
| 31669-31675 | Tillers crop intro (Cabbage Test, Dangling Carrot, Scallions, Pumpkin, Leeks, Pink / White Turnip) | crop credit 65479-65485 |
| 31941, 31942 | Squash Those Foul Odors, It's Melon Time | crop credit 66735, 66736 |
| 31945, 31946, 31947, 31949, 30527 | Tillers votes (Gina, Mung-Mung, Fung, Nana, Haohan) | harvest credit 66906-66910 |
| 32642, 32643, 32646-32650, 32653, 32657-32659, 32942-32945 | Work Orders (factions) | crop + harvest credits 65479-65485, 66906-66910, 70180, 70190, 70192 |
| 30534 | A Second Hand | "hire a farm hand": ask a Tillers friend (gossip) -> credit 59674 |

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
| 30052 | Weed War | parked | pull 100 weeds in Gai Lan's field (57385): "Weed War" summon spells 108158-108205 (Nasty / Ugly weeds 57306-57308, Tiny Weed object 210056), Step on Weed 108197 -> 57358. Next: who casts the summon spells (Weed War aura 108219). |
| 29725 | SI:7 Report: Fire From the Sky | parked | flashback: the player scouts three shrines as Sully (credit spells 103531-103533, 103722, no caster). Next: find the debriefing mechanics (vehicle / phase / area triggers). |
| 29898 | Sacred Waters | parked | "collect water from the four Sacred Bowls in the Den of Sorrow": bowl objects not in our DB, no Wowhead pins. Next: find the bowl object ids. |
| 29930 | What's Mined Is Yours | parked | ride the Jade Cart (56508) with Hao back to Emperor's Omen: vehicle escort with a path. |
| 29967 | Boom Goes the Doonamite! | parked | Rivett Clutchpop (56525) hands out Methane Grenades to fight a Jinyu wave; credit spell 106482 has no caster, grenade item unknown. |
| 30921, 30925 | The Motives of the Mantid, Niuzao's Price | parked | Tai Ho (61482) follows and searches mantid bodies for clues / statuette pieces (credits 61400-61403, 61673-61676). Needs a follower script. |
| 30929 | Bad Yak | parked | pet / feed apple / nudge / mount Ruthers (61163): four credits 61606-61609, no spells or gossip in our data. Next: find the retail interaction (gossip menu or spellclick). |
| 30930 | Pick a Yak | parked | Yak Lasso (120084) on a Wild Townlong Yak (61635), fight it, a "suitable" yak gives 61664. Needs the temperament script. |
| 30317 | Water, Water Everywhere | parked | borrow a kite from Wing Nga and water 35 Dusty Spots (59574) from the air: vehicle quest. |
| 30795 | Staying Connected | parked | The Tongue of Ba-Shon (118927) summons Cho's spirit 61297 in the Valley of Emperors; credit 61166 comes from that scene. |
| 31077 | Evie Stormstout | partly | pass 1: talking to Chen gives both credits. The retail eulogy scene (Evie's spirit 62965) is not played. |
| 31130 | A Visit with Lorewalker Cho | parked | chores at Cho's house (trim tree, paint walls, feed birds: credit spells 123307, 123371/123922-123924, 123946). Next: find the clicked objects. |
| 31186 | Dog Food | parked | the Dog (63955) eats Rockshell Snapclaw remains (credit 125022). Needs a pet-follow + eat script. |
| 31190 | The Mariner's Revenge | parked | Leviathan weak points 64222/64228/64229 not spawned: a vehicle/boss event. |
| 31211, 31216 | The Poisoned Mind, Dark Skies | parked | Kunchong 63625 kill credit (a vehicle the player drives, about 200 mantid). |
| 31277 | Surprise Attack! | parked | Shado-Pan finale battle at Niuzao Temple (credits 63911, 63920): a full event. |
| 31319 | Emergency Response | parked | Cho's Fireworks (125923, script effect) near Admiral Taylor 64491 (not spawned), Mishka, Sully. Needs a "credit every quest NPC nearby" script + Taylor's spawn. |
| 32684, 32685 | You Want Fish?, No Fishing Pole Necessary! | parked | Ben of the Booming Voice (70398) not spawned. Wowhead pins (Valley, -625.9 559.7) are 25-31 yd from our nearest spawn, so z is unsure. Next: a ground-height command, or the owner reads `.gps` there. |
| 29726 | SI:7 Report: Hostile Natives | parked | "inspect" the Suspicious Jade Statue 55380 (not spawned, no pins); the Lifelike one 55378 is spawned. Next: find the statue's spot and how inspecting works (spellclick?). |
| 29912 | The Fabulous Miss Fanny | parked | launch the turnip / watermelon / tofu (75256-75259, no spells on the items) from Miss Fanny onto Thunderfoot Ranch: a cannon/vehicle scene. |
| 30051 | The Great Water Hunt | parked | follow Mudmug (56474) and gather Gladewater from Swirling Pools in the Gilded Fan (30x credit 58793); pool object unknown. Farm-related (Tillers). |
| 30152, 30187 | The Sky Race, Flight Training: In Due Course | parked | fly through 10 balloon / flag checkpoints (58438) and the finish line (58530): needs checkpoint spawns + a ring/area-trigger credit. |
| 31084, 31085 | Bind the Glamour, Fires and Fears of Old | parked | Chief Rikkitun (62771) enchants the blade (credit 63119); the Ruining Fork (123226, dummy) on Iyyokuk + protect him until he escapes (63107, 63108): a scripted escape event. |

## Cut by Blizzard (ignore)
Wowhead: "no longer available within the game". Not worth fixing. The audit still lists them as broken.

| Quest | Title |
| --- | --- |
| 29713 | Standard Protocol |
| 29722 | A Lesson in Bravery |
| 29744 | Some "Pupil of Nature" |
| 30234 | Vicejaw (the hand-in NPC Ren Firetongue has no location) |
| 30282 | Burning Away the Filth |
| 30316 | Longshot |
| 30641 | Battle Helm of the Thunder King |
| 29767 | Fish Fry |

## Fixed
(move rows here with the date and the change that fixed them)

| Quest | Title | Fixed | How |
| --- | --- | --- | --- |
| 29733 | SI:7 Report: Lost in the Woods | 2026-12-09 q4 pass 1 | talk to Rell Nightwind (SmartAI gossip credit) |
| 29753 | Back to Nature | 2026-12-09 q4 pass 1 | subduing a Raging Beast Spirit counts (bottle release not scripted) |
| 29900 | An Ancient Legend | 2026-12-09 q4 pass 1 | Shade of Ling Heartfist drops the Song of the Vale |
| 29951 | Muddy Water | 2026-12-09 q4 pass 1 | Muddy Water pool gives the vial (GO SmartAI) |
| 30695 | Ahead on the Way | 2026-12-09 q4 pass 1 | Maw of Despair kill credit per pagoda |
| 30927 | Give Them Peace | 2026-12-09 q4 pass 1 | click the fallen Sentinel (spellclick 118952) |
| 31509 | Fear Takes Root | 2026-12-09 q4 pass 1 | already worked (bulb trap spell); the audit now sees it |
| 32226, 32528 | Into the Crypts | 2026-12-09 q4 pass 1 | already worked (event script summons Gura); the audit now sees it |
