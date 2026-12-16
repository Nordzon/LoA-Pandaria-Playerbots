# Quest backlog: the hard ones

Quests that a normal quest pass (skill `fix-quests`) **skips**, because they need a real script, a new system or research.
Each one stays here until it is fixed. When a quest pass fixes one, move its row to "Fixed" with the date and pass (passes are logged in `docs/QUEST-FIXES.md`).
`fix-quests` reads this file: anything listed here is not researched again unless the "Next step" has new information.
Open items are also counted as "broken" in `docs/PANDARIA-QUEST-AUDIT.md`. That is expected.

Status: **parked** (not started) · **research** (someone is finding out how it works) · **change** (has its own change folder) · **fixed**

## Groups (one change each, when their turn comes)

### Sunsong Ranch farm - change q5-sunsong-farm (farm built 2026-12-09; only this one left)
| Quest | Title | What is missing |
| --- | --- | --- |
| 30534 | A Second Hand | **fixed pass 14 (APPROX)**: talking to a Best Friend Tiller with the quest gives the credit (no farm-hand NPC). Was: no quest giver in the DB (retail: offered once a Tiller is Best Friend); then gossip "help on my farm" on that Tiller -> credit 59674, and a farm-hand NPC on the ranch. Not in q5 (needs Best Friend tracking + 10 gossip options) |

### Pet battle tamers (2026-12-12)
| Quest | Title | What is missing |
| --- | --- | --- |
| (group) | Pet battle tamers: "Grand Master X" (objective type 11, ~30 quests), Pandaren Spirit Tamer, Beasts of Fable, Grand Master Trixxy / Hyuna (not spawned) | the core only has wild pet battles (`HandlePetBattleRequestWild`); there is no NPC-tamer battle (team of 3 scripted pets). Givers / hand-ins are linked (passes 14-18) but the "defeat X" step cannot be done. Next: own change (tamer teams from TDB / Wowhead, request handler, win -> quest credit). |

### C++ scripts that check the pre-Cataclysm quest id (2026-12-16, found by pass 50)
Upstream scripts that gate a gossip option / event on the OLD quest id, while the live quest is the Cataclysm revamp
(same title, new id). The player has the new quest, the script sees nothing. Found with
`py -I modules/mod_arpg/sql/tools/stale_quest_refs.py` (scripts' quest checks whose id is not offered but a same-title quest is).
Fix pattern (pass 50): SmartAI + conditions for the live ids, or a
`// ARPG:` one-liner adding the new id.
| Quest (old -> live) | Title | Script |
| --- | --- | --- |
| 3628 -> 25701, 26171 | You Are Rakh'likh, Demon | **fixed pass 50** (Deathly Usher, `zone_blasted_lands.cpp`) |
| 1144 -> 26903 | Willix the Importer | `RazorfenKraul/razorfen_kraul.cpp` (escort) |
| 1249 / 1324 -> 1241-1245 | The Missing Diplomat | `zone_wetlands.cpp`, `zone_dustwallow_marsh.cpp` (chain parts share the title: check by hand) |
| 4291 -> 24732 | The Scent of Lar'korwi | `World/areatrigger_scripts.cpp` |
| 5742 -> 9598, 9600 | Redemption | `zone_eastern_plaguelands.cpp` (check: may be the Blood Elf / Draenei class quests, not a revamp) |
| 11180 -> 27188 | What's Haunting Witch Hill? | `zone_dustwallow_marsh.cpp` |
| 13159 -> 29830 | Containment | `World/npcs_special.cpp` |

## Single quests

| Quest | Title | Status | Why it is hard / next step |
| --- | --- | --- | --- |
| 30800 | Stealing Their Thunder King | parked | (2026-12-12 wiki: giver = Image of Cho summoned with the Tongue of Ba-Shon inside the Tomb of Conquerors micro-dungeon, Kun-Lai 48.8,47.3; Top Fragment on the right wall of the last room; no coordinates anywhere) object 211968 (Top Fragment of Lei Shen's Tablet) has no spawn. Wowhead only has dungeon-floor pins, which the pin tool can't convert. Next: read the coordinates from a floor map or a TrinityCore spawn. |
| 31291 | Uncovering the Past | probably works | 2026-12-16: 34 of its 36 credit spells are archaeology solve spells (ResearchProject.dbc), so solving Pandaren / Mogu artifacts gives the credit. Check in game when met. |
| 29898 | Sacred Waters | **fixed pass 12 (APPROX)** | reaching the Den of Sorrow's bottom pool (Emerald Fenflies) gives all four bowls; the bowl objects are still unknown. |
| 30317 | Water, Water Everywhere | **fixed pass 14 (APPROX)** | walking up to Wing Nga gives the 35 Dusty Spots (no kite, no spot positions anywhere). |
| 31077 | Evie Stormstout | partly | pass 1: talking to Chen gives both credits. The retail eulogy scene (Evie's spirit 62965) is not played. |
| 29726 | SI:7 Report: Hostile Natives | **fixed pass 12 (APPROX)** | talking to Little Lu gives the Suspicious Jade Statue step (statue never spawned, no pins). |
| 29713 | Standard Protocol | cut | Wowhead "no longer available" (Wowhead 2026-12-12, quest_cut_ids.txt) |
| 29767 | Fish Fry | cut | Wowhead "no longer available" (Wowhead 2026-12-12) |
| 30316 | Longshot | cut | Wowhead "no longer available" (Wowhead 2026-12-12) |
| 30641 | Battle Helm of the Thunder King | cut | Wowhead "no longer available" (Wowhead 2026-12-12) |
| 30765 / 30751 | Regaining Honor -> A Terrible Sacrifice (Kun-Lai, Shado-Pan) | parked | 30751 needs 30765, which nobody offers and nobody takes (pushed after Shado-Master Zhen dies in a scripted event; no ender in any data). Next: find the Zhen event / the ender (TrinityCore, Wowhead comments). |
| 30234 | Vicejaw | cut | Wowhead "no longer available" (Wowhead 2026-12-12) |
| 29894 | Spirits of the Water | **fixed pass 42 (APPROX)** | Elder Lusshan (56398) and Rassharom (54894) are spawned nowhere; the waterspeaking ceremony (105938) is a script. Next: Wowhead pins for both, then talk credits as APPROX. |
| 32710-32713 | Something Foul is Afoot, Agony and Anima, Zao'cho the Wicked, Rocks Fall, People Die | parked | scenario quests (Ruby Lake / Isle of Thunder scenarios we do not run). |
| 32127 | All Dead, All Dead (Krasarang, Horde) | **fixed pass 45 (APPROX: Brent on Mulkey's deck)** | Captain Mulkey 67627 has pins by the Bomb Wagon; Captain Brent the Black 67626 only offshore pins with no spawn near (a ship deck we do not have). Next: find the ship / Brent's z. |
| 32346, 32347, 32115, 32345 | Oi Ain't Afraid o' No Ghosts!, Eviction Notice, Shackles of the Past, We're Not Monsters! | **fixed pass 46 (APPROX camps at the single Wowhead pins)** | Spiritbound Brutalizer / Reliquary Blood Knight / Troubled Slave Spirit: 0-1 Wowhead pins (the one Brutalizer pin is in the Lion's Landing battlefield, probably wrong). |
| 32421 | Nowhere to Run (Vereesa Windrunner) | parked | Vereesa 68687 and the Sunreaver Dragonhawks 68762 have no pins anywhere. |
| 13800 | Get My Keys! (Nagrand) | parked | Wowhead "live" but lists no giver; Dr. Finger's Keys has no source. Probably dead. |
| 31834 | Begin Your Training: Master Cheng (monk 20) | parked | locked behind 31856 (Wowhead: cut, but listed as step 1 of its series); the objective is Master Cheng's training (credit 66138) and Master Cheng 66138 is spawned nowhere. Needs the training scene. |
| 32155 | Necessary Breaks (Krasarang, Rusty Valve x7) | parked | no giver or hand-in in our DB, TDB or Wowhead (probably a rotating Lion's Landing daily); Rusty Valve 93191 has no source. |
| 32119 / 32344, 32120, 32126, 32133 (32128 fixed pass 47, APPROX) | It Is A Mystery, Legacy of Ogudei, Tear It Up, Another One Bites the Dust, Sentry Wards (Krasarang, Domination Point / Lion's Landing dailies) | parked | checked 2026-12-16: the credit targets (Anomaly 68272, Supply Drop 67639, ships 67505 / 67566, ward locations 67742-67744) and the Ogudei spirits have no pins on Wowhead or TDB, and Lion's Landing has no town hall / docks / barracks subareas in AreaTable. Next: positions from a video / guide, then pass or area credits. |
| 32391, 32392 | The Ruins of Korune, The Divine Bell (Horde, Ishi) | parked | Ishi 68337, Sarannha Skyglaive 68472, Tak-Tak's Kite 68725: no pins anywhere (2026-12-16). Ruins of Korune = area 6619 (Kun-Lai), so 32391's step could be an area credit once Ishi has a spot. |
| 32181-32186 | Beastmaster's Quarry (Krasarang, Horde / Alliance hunts) | parked | Wowhead "giver" is the beast itself (Ancient Bloodcrown Crane 67436 / 67503, Colossal Viseclaw 67508, Krasari Elder 67498): started by tracking the beast; 67503 / 67508 / 67498 spawned nowhere. Next: pins + an item-start or kill-start rule. |
| 32416-32423 | Jaina's Resolution ... What Had To Be Done (Vereesa Windrunner chain) | parked | Vereesa 68687 gives / ends five of them and has no pins anywhere. |
| (check) | Quest NPCs whose only spawns are in a phase nobody grants | checked 2026-12-16 (pass 42), no fix | Darkshore spirits 33131-33133 get their phase from spell_area while 13567 / 13568 / 13597 are taken; Storm Peaks Njormeld from spell_area 55952 / 61209 (12924 / 12966); Desolace 35506 / 35510 (escort 14198), Grizzly Hills Gan'jo (death realm), Azshara 36436, Hyjal 40178, Uldum 47940 get it from SmartAI / C++ quest scripts. Not orphans; nothing to add. |
| 33146, 33358 | Noodle Time, Noodle Time: Bonus | parked | Halfhill Noodle Stand scenario (73417 / 74052 credits from the scenario). |

## Old world (q6-classic-quests, `audit_quests.py --classic` -> docs/CLASSIC-QUEST-AUDIT.md)
Wowhead check 2026-12-10: of 141 broken, 71 are cut. Treated as cut too (givers have no spawns since Cataclysm, Wowhead page
still "live"): the Felwood Cenarion Plant Salve / corrupted plant quests (996-5891), the AQ Signet Ring chain (8748-8766),
Mathredis librams (4463-4484), Jediga / Kim'jael / Loh'atu deliveries.

| Quest | Title | Status | Why it is hard / next step |
| --- | --- | --- | --- |
| 27885, 27886 | The Warden's Game, The Sentinel's Game (Badlands) | approximated (pass 28) | real statue puzzles: pawns 46344 / 46395 / 46397, controllers 46339 / 46396 and their click spells exist nowhere (ours, TCPP). Next: Wowhead pins for the pawn square + C++ puzzle (click rotates / moves a pawn, all inward / beam connects -> credit). |
| 24591 | Changing of the Gar'dul | parked | no hand-in listed anywhere (Wowhead too); top-of-tower credit 37843. |
| 25285, 25289, 25295, 25393 | Gnomeregan training (In and Out, One Step Forward, Press Fire, Operation: Gnomeregan) | cut | Wowhead "no longer available" (quest_cut_ids.txt); the old Operation: Gnomeregan event. |
| 29096, 29109, 29111, 13975 | Mor'shan / Crossroads caravans | **fixed (APPROX)** | pass 8 area credits along the road + pass 33 Rocco speak credit (29109); no kodo ride. |
| 27715 | The Day that Deathwing Came | **fixed pass 11 (APPROX)** | talking to Martek gives all four story credits; the flashback rides are not played. |
| 28226 | Scrapped Golems | **probably works (pass 33)** | War Reaver's C++ casts one of 4 part spells on death (80%), each summons a War Reaver Parts object whose gossip gives the item (menus 12382-85 present). Our 89415 (parts A+B) is a damage spell, so 1 drop in 4 makes nothing; all 4 items still drop. Next: only if the owner finds it too slow. |
| 27989 | Ruumbo Demands Honey | **probably works (pass 33)** | Honey Stick (88254) targets Felwood Honey Bunny 47308 (26 spawns, condition present); C++ `npc_felwood_honey_bunny` gives the Honey Glob on hit. Check in game. |
| 13906, 29034 | They Grow Up So Fast (Un'Goro, Winterspring) | not broken (pass 11) | teeth / whiskers are rewards of the pet-care dailies (13889..., 29035...); the audit now counts quest reward items. |
| 26629 | Seeing Where Your Loyalties Lie | **fixed pass 11 (APPROX)** | Seahorn hands you his head when you talk to him with the quest. |
| 26812 | High Priestess Jeklik | **fixed pass 42** (auto-submit, as 26553) | no hand-in NPC anywhere (ours, TDB, TCPP); Zul'Gurub raid quest of the old raid. |
| 12238 | Cleansing Drak'Tharon | parked | credit through the 50440 dummy chain in the dungeon; needs a script. |
| 28252, 28435, 28745, 26553, 29437, 27940 | The Kodocaller's Horn (x2), Screechy Keen, High Priestess Jeklik, The Fallen Guardian, Dirty Birds | **fixed 2026-12-11 (pass 10)** | no hand-in in our DB, TDB, TCPP or Wowhead: given QUEST_FLAGS_AUTO_SUBMIT (complete from the quest log). Owner check BW. |

## Outland / Northrend / Cataclysm zones (q6, 2026-12-10)
What is still broken after pass 3 / 4 is listed in docs/OUTLAND-, NORTHREND-, CATA-QUEST-AUDIT.md (9 / 16 / 43); mostly
vehicles (Fel Reaver, Fel Cannons, abomination control, wyrm, siege tanks), escorts / caravans and scripted events
(Tirion's Gambit, Vashj'ir scouting with credit bunnies that have no spawns). Pass 5 (2026-12-10) gave the scouting ones area credits (no bunny spawns in our DB, TDB or Wowhead pins).

Parked in pass 7 (2026-12-11, overnight; most fixed in pass 11 the same morning, see the rows). Also fixed in pass 11: 28622 Three if by Air (flare spell near the three spawned flare spots, real fix), 13364 / 13403 Tirion's Gambit (reach the Cathedral of Darkness, APPROX), 28598 Aiming High (talk to Fargo, APPROX). Left: 13800 Get My Keys! (no source anywhere, giver chain 13799 not offered: probably cut), 25464 / 27922 (C++ handles them).

| Quest | Title | What is missing | Next step |
| --- | --- | --- | --- |
| 26193 | Defending the Rift (Deepholm) | **fixed pass 11 (APPROX)**: Captain Taylor spawned next to Hydrius | owner check BX |
| 26971 | The Binding (Deepholm) | **fixed pass 11 (APPROX)**: Torunscar summons Lorthuna on quest accept | owner check BX |
| 27932 | The Axe of Earthly Sundering (Deepholm) | Sundered Emerald Colossus 44229: no spawn data anywhere | find spawn data (sniff / other core) |
| 10168, 11022, 12516 | What the Soul Sees, Speak with Mog'dorg, Too Much of a Good Thing | **fixed pass 11**: D'ore + Supplicant hand-spawned (APPROX); 12516 already worked (Prophet SmartAI update-template, audit now sees action 36) | owner check BX |
| 27922 | Traitors! (Uldum) | nothing: C++ `go_neferset_frond` completes it on use; the audit cannot see C++ scripts (false positive) | none |
| 13800 (13906 / 29034 not broken: daily rewards; 10565 + 26629 fixed pass 11: 10565 already worked via change-item spell, audit fixed; 26629 Seahorn hands the head on talk, APPROX) | Get My Keys!, They Grow Up So Fast (x2) | item given by a script we do not have (charged crystal spell 37172, Dr. Fingers 33801 not spawned, Seahorn's head, pet-quest items); no loot rows in our DB, TDB or TCPP | look up how each item is obtained, then a loot row or a small spell script |
| 13342, 13344, 13358, 13365 | Not a Bug (Icecrown, x4) | **fixed pass 11 (APPROX)**: rod makes Dark Matter natively (trigger 60531); walking up to the standing Dark Messenger = summoned | owner check BX |
| 25464 | The Return of Baron Geddon (Hyjal) | probably works: C++ `spell_weakening` + the staff's periodic trigger; the audit cannot see that | check in game |
| 10911, 12270, 25949, 28043, 27715, 28486 | Fire At Will!, Shred the Alliance, Blood and Thunder!, How to Maim Your Dragon, TDDC: What Really Happened, Salhet's Gambit | **fixed pass 11 (APPROX)**: walk-up / kill / talk stand-ins for vehicles and scripted scenes | owner check BX |
| (audit) | Flanis' / Kagrosh's Pack, Elder Kuruti's Response, Scrapped Golems parts, Deadwood Honey Glob | not broken: C++ scripts hand them out; the audit now counts item ids on C++ "item" lines (pass 8) | none |

## Class / profession categories (first audit 2026-12-12, docs/CLASS-PROF-QUEST-AUDIT.md)
| Quest | Title | Status | Why it is hard / next step |
| --- | --- | --- | --- |
| 32295, 32307, 32758 | An Unusual Tome, Reader for the Dead Tongue (warlock Green Fire chain, level 90) | parked | the tome item that starts 32295 is not linked (no item with startquest) and the Language / Purpose credits 67944 / 67945 have no source; the chain continues into Throne of Thunder. A change of its own if the owner wants Green Fire. |
| 9362, 9364 | Warlord Krellian, Fragmented Magic (mage) | parked | Wowhead "live" but lists no giver; our giver Archmage Xylem 8379 has no spawn (Azshara changed in Cataclysm). Probably dead; next: Wowhead comments. |
| 33021 / 33139 | Secrets Lost, Forever? (cooking, Lin family noodle recipe) | parked | chain 33020 (Lin Chao-Wei: defeat the Sha of Doubt) -> 33107 (auto-accept: read the scroll, defeat the Ghost of Lin Da-Gu 72726) -> 33021. 2026-12-16: 33020 has no hand-in anywhere and is not handed in from the log; the ghost is spawned nowhere. Next: Wowhead for 33020's hand-in, then a summon of the ghost on reading the scroll. |
| (category) | Pandaren Campaign (-397, 18 broken), Landfall / Krasarang 5.1 (-396, 29), The Zandalari 4.1 (-380, 18), Brawler's Guild (-399, 14), Legendary cloak / Atiesh (-344, 7) | parked | event / faction systems: scripted scenes, vehicles, scenario credits, Brawler rank items; each is a change of its own. Audit: `audit_quests.py --zones -397,-396,-380,-399,-344 --out <file>`. Owner to pick if wanted (Landfall = Krasarang level-90 dailies). |
| 31308 ... 31591 | Learning the Ropes (12 battle-pet tutorial variants) | **fixed pass 14** | a won PvE pet battle now gives credit 65355 (`// ARPG:` line in PetBattle.cpp next to upstream's "Got one!" capture credit). |

## Capitals / dungeons / raids / PvP (first audit 2026-12-12, docs/OTHER-ZONES-QUEST-AUDIT.md)
| Quest | Title | Status | Why it is hard / next step |
| --- | --- | --- | --- |
| (98 ids) | not yet checked on Wowhead | research | Wowhead answered 403 after ~400 pages (2026-12-12 04:00). Next: rerun `wowhead_quests.py --ids` on the audit's broken + not-offered ids with `WH_DELAY=6` another day, add cut ones to quest_cut_ids.txt. |
| (group) | Alterac Valley (~30 live: supplies, Call of Air, stables, towers) | parked | battleground NPCs / credit markers: PvP system, not single-player content. |
| (group) | Icecrown Citadel Ashen Verdict rings (A Change of Heart, Path of X) | parked | raid: Ashen Band items come from the Ashen Verdict reputation chain; not checked. |
| (group) | Tol Barad Peninsula Alliance hub (Commander Stevens, Sergeant Parker, 2nd Lt. Wansworth) | parked | givers are spawned by the core's Tol Barad battlefield (`BattlefieldTB.h`: Parker / Zanoth always + one of three per cell block, keep courtyard ~(-1229, 975, 121)), but `TolBarad.Enable = 0` in worldserver.conf. Owner question (OWNER-CHECKS-QUESTS): turn the battlefield on (battles every 150 min) or spawn the 8 givers statically? |
| 13151 | A Royal Escort (Culling of Stratholme) | parked | Chromie at the end is spawned by the instance script (probably fine; check in game). |
| 13538, 13539 | Southern Sabotage, Toppling the Towers (Wintergrasp) | parked | PvP tower kill credits. |
| 27829, 27894, 28329 | The Wrath of a Dragonflight (Badlands), Angry Scrubbing Bubbles | probably works | 2026-12-16: the Badlands allies who offer 27829 / 27894 (Eric, Baelog, Olaf / Amakkar, Gargal, Jurrix) are summoned by spell_area 87262 / 87589 while 27828 / 27891 run; the audit no longer flags these. 28329 is on no audit list either. Check in game if met. |

## Not offered but live on Wowhead (checked 2026-12-09 with `wowhead_quests.py`)
Of the audit's 181 "not offered" quests, Wowhead marks 150 as cut / obsolete (ignore). 31 are live; 32722 / 32724 Forge Ahead!
got their giver link (pass 3). The rest have no giver on Wowhead either: they start from an event, an item, a level-up push
or an area (many have the auto-accept flag). Each needs its own start research (Wowhead comments, TrinityCore C++).

| Quest | Title | How it probably starts |
| --- | --- | --- |
| 30587, 30596, 32461, 31857-31861, 31989 | Yakity Yak, A Zandalari Troll?, Order of the Cloud Serpent, monk training | have starters now (checked 2026-12-16) |
| 30673, 30680, 30681, 30710, 30765, 31518 | Holed Up (x3), Provoking the Trolls, Regaining Honor, The Vale of Eternal Blossoms (Kun-Lai, Zandalari attack) | scripted event chain |
| 31877, 31530, 30677 | The Inkmasters of the Arboretum (weekly), Mission: The Hozen Dozen, Shuttle Service | no starter in our DB, TDB or Wowhead (2026-12-16); 30677 has no hand-in either |
| 32205, 32492, 32622, 32720, 32721 | Isle of Thunder dailies / intro | daily-hub scripts (assignment choice) |

Lower zones (checked 2026-12-11 with `wowhead_quests.py`, 148 quests): live with a Wowhead giver we have = 14018 (linked, pass 12); area-pushed kill quests 26105 / 26124 / 25542 / 25543 now offered by their hand-in NPC (pass 13). The rest are breadcrumbs / auto-pushed (13921, 27636, 28064, 28143, ZG portal 26552 / 26554, Signal the Attack 27498 / 27499 item) or placeholders.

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
| 32337, 32379 | The Head, Legacy of the Korune | 2026-12-16 pass 39 | (APPROX) Skiggit drops the Mallet Head, Royal Finder talkable; Sha-weavers drop the third Korune clue |
| 32401, 32399 | Breath of Darkest Shadow (A / H) | 2026-12-16 pass 39 | (APPROX) Incarnation of Hatred / Blademaster Ishi kill gives the bell / Anduin credits |
| 33230, 30615 | A Flash of Bronze..., A Zandalari Troll? (Horde) | 2026-12-16 pass 39 | offered by Kairoz / Shademaster Kiryn (chain push gaps) |
| 32236, 32237, 32238 | Bug Off!, Precious Resource, Universal Remote-Explode | 2026-12-16 pass 38 | Bixy Buzzsaw spawned (x3, friendly); sprayer near-credit, 11 Faulty Valves with use credit; (APPROX) Shale Shards per spider kill |
| 32414, 32460 | Darnassus Attacked?, Tracking the Thieves | 2026-12-16 pass 38 | Seamus talkable + portal to Darnassus, Jaina spawned; (APPROX) 32460 = talk to Jaina |
| 32326, 32330 | Insertion, What's in the Box? | 2026-12-16 pass 38 | (APPROX) Nazgrim talk = portal + Fanlyr spawned in Darnassus; Silvermoon NPCs for 32330 spawned, talk / kill credits |
| 32816 | Path of the Last Emperor | 2026-12-16 pass 38 | (APPROX) reaching Lorewalker Cho on the summit gives the five rope anchors |
| 32143 | A Kind of Magic | 2026-12-16 pass 38 | no hand-in anywhere: completes from the quest log |
| 11537, 11538 | The Battle Must Go On | 2026-12-16 pass 37 | Shattered Sun Banner (45030) on the Emissary's corpse gives the impaled credit |
| 32139 | Stacked! | 2026-12-16 pass 37 | lumber piles (133818) credit |
| 29328, 29329, 29330 | Elemental Bonds: Desire / Patience / Fury | 2026-12-16 pass 36 | (APPROX) the fight's enemies give the credits (no event controllers) |
| 32192 | Bloodlines | 2026-12-16 pass 36 | (APPROX) Korune Guardian kills free the blood elves |
| 32256, 32351, 32355, 32363, 32376 | campaign kite quests | 2026-12-16 pass 36 | (APPROX) walk up to the person you are sent to |
| 24695 | Ever Watching From Above | 2026-12-16 pass 36 | all four observation levers credit when pulled (no observation scenes) |
| 26388 | Twilight Skies | 2026-12-16 pass 36 | (APPROX) talk to Friz Groundspin = flew with the fleet, teleport to Admiral Stonefist |
| 13988 | A Growing Problem | 2026-12-16 pass 35 | (APPROX) reaching Jerrik Highmountain on Thunderhead Summit counts |
| 32338 | The Harmonic Ointment | 2026-12-16 pass 35 | The Blade (61010) hostile again (TDB faction 14) and drops the Ointment for the quest |
| 26811, 26813 | Through the Troll Hole, Plunging Into Zul'Gurub | pass 5 (found 2026-12-16) | area credit on entering Zul'Gurub |
| 31519-31528, 31998-32007 | A Worthy Challenge (9 dungeons, A + H) | 2026-12-16 pass 35 | (APPROX) killing the dungeon's last boss counts (no Challenge Mode); Shado-Pan: Sha of Violence (Taran Zhu yields) |
| 29886 | Zen Healing | 2026-12-16 pass 35 | hand-in Mishka had no quest-giver flag (TDB 83) |
| 29984, 29987, 29989 | Unyielding Fists: Trials of Bamboo / Wood / Stone | 2026-12-16 pass 35 | (APPROX) hit the matching stack next to Master Bruised Paw |
| 30827 | What Lies Beneath | 2026-12-16 pass 35 | (APPROX) talk to Yalia, light the totems, talk again |
| 27905 | Tailgunner! | 2026-12-16 pass 35 | (APPROX) talk to Harrison Jones on the obelisk = escaped + teleport to the landing |
| 29272 | Need... Water... Badly... | 2026-12-16 pass 35 | (APPROX) accepting counts the escort |
| 25218 | Undersea Inflation | 2026-12-16 pass 35 | balloon filled at an Air Source; broken TDB caster condition dropped |
| 8149, 8150 | Honoring a Hero | 2026-12-16 pass 33 | tribute near the monument gives the credit and the quest event |
| 31190 | The Mariner's Revenge | 2026-12-10 q4 pass 6 | (simplified) Jiao made hostile; killing it gives the 80 weak-point hits, no harpoon boat |
| 31211, 31216 | The Poisoned Mind, Dark Skies | 2026-12-10 q4 pass 6 | (simplified) on foot: Dread Wastes mantid kill = 5 Mantid slain, kunchong / Dread Behemoth = 1; "speak to Xaril" on opening him (TalkOnHello hook) |
| 31084 | Bind the Glamour | 2026-12-10 q4 pass 6 | (simplified) talking to Chief Rikkitun = blade enchanted |
| 31085 | Fires and Fears of Old | 2026-12-10 q4 pass 6 | (simplified) Ruining Fork near Iyyokuk (65305) = used + escaped, no escape event |
| 29912 | The Fabulous Miss Fanny | 2026-12-10 q4 pass 6 | (simplified) talking to Miss Fanny (gossip flag added) launches all three foods |
| 31130 | A Visit with Lorewalker Cho | 2026-12-10 q4 pass 6 | (simplified) talking to Cho at his house (56287) does the three chores |
| 31001, 31189, 31254/31255, 31367/31368, 32321, 33228, 33335 | "Speak to X" objectives | 2026-12-10 q4 pass 6 | opening the NPC now counts (core credited "speak to" only from a spell click) |
| 30052 | Weed War | 2026-12-09 q4 pass 5 | 14 weeds spawned (Wowhead pins); click = retail pull spell 108197, regrow 15 s |
| 29930 | What's Mined Is Yours | 2026-12-09 q4 pass 5 | (simplified) arriving at Emperor's Omen = Jade Delivered, no cart ride |
| 29744 | Some "Pupil of Nature" | 2026-12-09 q4 pass 5 | entering the Woods of the Lost gives the credit |
| 31277 | Surprise Attack! | 2026-12-09 q4 pass 5 | (simplified) reaching Ban Bearheart outside Niuzao Temple = Join Battle, no battle event |
| 30282 | Burning Away the Filth | 2026-12-09 q4 pass 5 | (simplified) each Shado-Pan Torch use = one banner |
| 30921, 30925 | The Motives of the Mantid, Niuzao's Price | 2026-12-09 q4 pass 4 (simplified) | no Tai Ho follower: each mantid kill rolls every clue / statuette piece at 35% |
| 30240, 30242 | Survival Ring: Flame / Blades | 2026-12-09 q4 pass 4 (simplified) | no hazards: entering the ring (near controller 58953) gives the credit |
| 31022 | Kypari Zar | 2026-12-09 q4 pass 4 (simplified) | using the Sonar Tower gives both credits (no Korven defense event) |
| 31186 | Dog Food | 2026-12-09 q4 pass 4 (simplified) | killing a Rockshell Snapclaw = Dog Fed; 14 Snapclaws spawned |
| 29967 | Boom Goes the Doonamite! | 2026-12-09 q4 pass 4 (simplified) | killing Riverstride Jinyu counts as the attackers (no wave event) |
| 29725 | SI:7 Report: Fire From the Sky | 2026-12-09 q4 pass 4 (simplified) | talking to Sully gives the four credits (no flashback) |
| 30930 | Pick a Yak | 2026-12-09 q4 pass 4 (simplified) | Yak Lasso within 15 yd of a Wild Townlong Yak gives the credit (no fight) |
| 30795 | Staying Connected | 2026-12-09 q4 pass 4 (simplified) | using the Tongue of Ba-Shon gives the credit |
| 31127, 31128, 31220, 31221 | The Challenger's Ring (Chao, Lao-Chin, Nurong, Tenwu) | 2026-12-09 q4 pass 3 | gossip "I challenge you!" on the garrison fighter -> challenge credit, fight, yields at 15% -> defeat credit |
| 32722, 32724 | Forge Ahead! | 2026-12-09 q4 pass 3 | giver link (Wowhead: Scout Captain Elsia / Daelin) |
| 33161 | A Timeless Tour | 2026-12-09 q4 pass 2 | entering each of the 6 areas gives its credit (arpg_quest_area_credit) |
| 30152, 30187 | The Sky Race, Flight Training: In Due Course | 2026-12-09 q4 pass 2 | flying within 30 yd of each Race Flag = checkpoint, Finish Line after 10 (arpg_quest_pass_credit); flag 58480 + Finish Line spawned |
| 30051 | The Great Water Hunt | 2026-12-09 q4 pass 2 | walking up to a Swirling Pool gives 3 Gladewater (no Mudmug escort) |
| 30929 | Bad Yak | 2026-12-09 q4 pass 2 | gossip menu on Ruthers: pet / apple / nudge / mount |
| 31319 | Emergency Response | 2026-12-09 q4 pass 2 | Cho's Fireworks within 20 yd of Taylor / Mishka / Sully (arpg_quest_spell_near_credit); Taylor spawned |
| 32684, 32685 | You Want Fish?, No Fishing Pole Necessary! | 2026-12-09 q4 pass 2 | Ben of the Booming Voice spawned at the Wowhead pin, z from `.arpg test height` |
| 31669-31675, 31941, 31942 | Tillers crop intros | 2026-12-09 q5 | planting the crop on your Sunsong farm gives the crop credit |
| 31945-31949, 30527 | Tillers votes | 2026-12-09 q5 | harvesting the crop (harvest spells credit) |
| 32642-32659, 32942-32945 | Work Orders | 2026-12-09 q5 | plant + harvest on the farm |
| 30254-30256 | Learn and Grow II-IV | 2026-12-09 q5 | tutorial plots + EZ-Gro crop: till / plant / water / harvest credits |
| 29733 | SI:7 Report: Lost in the Woods | 2026-12-09 q4 pass 1 | talk to Rell Nightwind (SmartAI gossip credit) |
| 29753 | Back to Nature | 2026-12-09 q4 pass 1 | subduing a Raging Beast Spirit counts (bottle release not scripted) |
| 29900 | An Ancient Legend | 2026-12-09 q4 pass 1 | Shade of Ling Heartfist drops the Song of the Vale |
| 29951 | Muddy Water | 2026-12-09 q4 pass 1 | Muddy Water pool gives the vial (GO SmartAI) |
| 30695 | Ahead on the Way | 2026-12-09 q4 pass 1 | Maw of Despair kill credit per pagoda |
| 30927 | Give Them Peace | 2026-12-09 q4 pass 1 | click the fallen Sentinel (spellclick 118952) |
| 31509 | Fear Takes Root | 2026-12-09 q4 pass 1 | already worked (bulb trap spell); the audit now sees it |
| 32226, 32528 | Into the Crypts | 2026-12-09 q4 pass 1 | already worked (event script summons Gura); the audit now sees it |
