# Quest fixes: how they are tracked

Owner 2026-12-11: quest fixes are committed as soon as their run is green, are not kept in the master spec
(`openspec/specs`), and their owner checks are optional (`OWNER-CHECKS-QUESTS.md`). This file replaces the change folders
for quest work.

| What | Where |
| --- | --- |
| How to run a pass | skill `.claude/skills/fix-quests/SKILL.md` |
| Each pass (date, what, numbers, commit) | **Pass log** below, one row per pass |
| Quests still broken, hard ones, cut ones | `QUEST-BACKLOG.md` |
| Stopgaps (teleport instead of a ride) | `QUEST-STOPGAPS.md`; real vehicle / phasing fixes: `QUEST-FIX-PLAYBOOK.md` |
| What to try in game (optional) | `OWNER-CHECKS-QUESTS.md` |
| Audit reports | `PANDARIA-`, `CLASSIC-`, `OUTLAND-`, `NORTHREND-`, `CATA-QUEST-AUDIT.md` (`audit_quests.py`); class + profession categories: `CLASS-PROF-QUEST-AUDIT.md` (`--zones -61,-81,...` negative QuestSortIDs); every other zone (capitals, dungeons, raids, PvP): `OTHER-ZONES-QUEST-AUDIT.md` (`--zones` = all positive QuestSortIDs no region dict has). The audit treats an NPC that an instance script makes with `UpdateEntry(NPC_X, ALLIANCE)` as present (Horde NPC turned Alliance: Uldaman, BRD, SFK, Hellfire dungeons). Two more reports: `EVENTS-MISC-` and `HOLIDAY-OTHER-QUEST-AUDIT.md`; the `--zones` list of each of the four extra reports is in `sql/tools/audit_zone_sets.txt` (name, list). Since pass 33 the audit is strict by default: a credit NPC that only a spell nothing casts would summon counts as missing, and playerbots C++ ids, core `KilledMonsterCredit` lines and `spell_area` spells count as sources; `--loose` gives the old view |

**Rules**
- No openspec change folder for a quest pass. Each pass is one SQL file `sql/world/YYYY_MM_DD_NN_arpg_quest_fixes_<what>.sql`,
  committed and pushed right after its green run, with the message `quests: <what>`.
- A new generic credit mechanism (C++ table + hook) gets a line in **Credit tools**, a test in `arpg/tests/84-quest-credit.gmtest`,
  and a CODEMAP row. No change folder needed. A larger quest *system* (e.g. the Sunsong farm) is still a normal change.
- `APPROX:` in an SQL comment = the quest's goal, NPCs and reward kept, a scripted scene or vehicle replaced by something simpler.

## Credit tools (what the code guarantees)
All read at start and by `.arpg reload`. Code: `src/World/QuestCredit.{h,cpp}`, hook `ArpgHooks::TalkOnHello`. Test: 84-quest-credit.

| Tool | Behaviour |
| --- | --- |
| `arpg_quest_spell_credit` | A dummy quest spell (item or clickable object) on its target gives the row's kill credit, plus its optional follow-up spell. A spell with no row gives nothing. |
| `arpg_quest_spell_near_credit` | The spell used within `range` of the listed NPC (or gameobject, `is_object` 1) gives the credit; `event_quest` also marks that quest's event as happened (quests flagged EXPLORATION_OR_EVENT). After editing, re-bind `spell_arpg_quest_credit` from both spell tables. |
| `arpg_quest_kill_credit` | Killing the creature (or its Champion / Superunique copy) gives `amount` of the credit to the killer and group members within 100 yd who have the quest open (stand-in for a scripted scene or vehicle). |
| `arpg_quest_area_credit` | Entering the area gives the credit (only on area change). The key is (area, quest, credit). |
| `arpg_quest_pass_credit` | Coming within `range` of a spawn gives the credit, once per spawn per player (optional `need_objective`). |
| `Arpg.Quest.TalkOnHello` 1 | Opening an NPC's gossip or quest window counts for its "speak to" objectives. |
| Vehicle quests (q3) | Quests whose vehicle nobody handed out: summoned on accept or from gossip (`2026_12_03_02/03_arpg_vehicle_quests*.sql`). |
| Champion exclusion (pass 37) | A monster whose quest rule is keyed by its entry never becomes a Champion: SmartAI with quest credit (actions 15 / 26 / 33) or a spell-hit on an item's spell, per-spawn SmartAI of that kind, `arpg_quest_weaken`, creature rows of `arpg_quest_spell_near_credit`. Computed at load / `.arpg reload` (`Monsters/Champions.cpp`), so new quest rows are covered without a list. |

## Pass log
Broken counts are from the audit of that region (before -> after).

| Date | Pass | What | Broken | Commit |
| --- | --- | --- | --- | --- |
| 2026-12-02 | q1 | 25945 wagon quest handed in without the ride | - | 8a4b957f |
| 2026-12-03 | q2 | 26058 Krom'gar guns, Bombers, phases (playbook case) | - | e65d3a84 .. 2c81c611 |
| 2026-12-03 | q3 | 26082, 26649, 26697 + TCPP click port: vehicle handed out | - | ac963697 |
| 2026-12-09 | q4 step 2 | dummy-spell credit, missing Pandaria givers | Pandaria 99 -> 85 | 0317d2e0 |
| 2026-12-09 | pass 1 | 7 quests by SQL, backlog started | Pandaria 85 -> 75 | 92c49a40 |
| 2026-12-09 | pass 2 | area / pass-by / spell-near credit tables, 8 quests | Pandaria 46 -> 38 | d907592d |
| 2026-12-09 | pass 3 | Challenger's Ring, Forge Ahead!, Wowhead check tool | Pandaria 38 -> 34 | ded91a3d |
| 2026-12-09 | pass 4 | 10 scripted quests simplified | Pandaria 33 -> 23 | aaa84cc7 |
| 2026-12-09 | pass 5 | Weed War weeds, area and pass credits | Pandaria 23 -> 18 | 85129c04 |
| 2026-12-10 | pass 6 | TalkOnHello hook, kill credit table, 7 simplified | Pandaria 18 -> 11 | 3608db51 |
| 2026-12-10 | old world 1 | cut list (103), 10 quests credited | old world 141 -> 29 | 6f87d1b1 |
| 2026-12-10 | old world 2 | item spells, manacles, survivors, Ritual Gems | old world 29 -> 19 | 11aeb482 |
| 2026-12-10 | passes 3+4 | Outland, Northrend, Cataclysm credits (23 quests) | Outland 19 -> 9, Northrend 27 -> 16, Cata 54 -> 43 | 9917bae9 |
| 2026-12-10 | pass 5 | scouting quests by area | old world 19 -> 17, Cata 43 -> 38 | 129cbbd1 |
| 2026-12-11 | pass 7 | Therazane / Maruut / Seer Olum spawns, Lab Work, item spells | Cata 38 -> 32, Northrend 16 -> 15, Outland 9 -> 8, old world 17 -> 15 | 74758e29 |
| 2026-12-11 | pass 8 | talk, reach and click credits (16 quests) | Cata 32 -> 18, Outland 8 -> 5, old world 15 -> 11 | e6319dae |
| 2026-12-11 | pass 9 | vehicle quests on foot, Warsong Hold giver | Northrend 15 -> 8, Cata 18 -> 15, old world 11 -> 10 | c75b4de2 |
| 2026-12-11 | pass 10 | complete from the log, defend and ride quests | Cata 15 -> 10, old world 10 -> 4 | d7085ec6 |
| 2026-12-11 | passes 11-12 | tier 2/3: simple scripts and APPROX stand-ins | Cata 10 -> 2, Northrend 8 -> 0, Outland 5 -> 1, old world 4 -> 0, Pandaria 11 -> 9 | e2103c1a |
| 2026-12-11 | pass 13 | hand-in NPC offers 4 area-pushed kill quests | - | cf2da3cb |
| 2026-12-12 | pass 14 | 154 more cut quests marked (Wowhead), monk Peak breadcrumbs, pushed quests at the hand-in NPC, 30317 / 30534 APPROX, 3 chain follow-ups the core never pushed | Pandaria 9 -> 1 (6 cut), not offered: Pandaria 177 -> 20, lower zones 168 -> 25; class/profession categories audited first time: 66 unoffered -> 5 (57 cut), Nat Pagle link | 55610529 |
| 2026-12-12 | pass 15 | first audit of capitals / dungeons / raids / PvP (OTHER-ZONES); audit sees instance-script Horde->Alliance NPC swaps; 333 more cut; BRD Seymour swap (C++), 26830 / 30105 APPROX | other zones 304 -> 113 (rest: Alterac Valley, ICC, Tol Barad, raids, 98 not yet checked on Wowhead), not offered 206 -> 39 | 59a92853 |
| 2026-12-12 | pass 16 | quest NPCs hostile here but friendly in TDB (pet tamers, Lor'themar, Lorewalker Cho, Ben, Daelin, Card Trader Leila + script, Grundig, Banehollow); 32248 hand-in King Varian | (no audit change: the audit does not read factions) | b472a370 |
| 2026-12-12 | pass 17 | giver / hand-in links from TDB 12.1 where our DB has none and TDB's NPC is spawned here: 105 givers, 27 hand-ins, 1 object (battle-pet trainer chains, Landfall dailies, campaign steps, 29612 The Art of War, Tempest Keep hand-ins at A'dal, Heroic Deeds, Proving Grounds, Noodle Time); Zino 67534 friendly; not linked: 27829/27894/28329 (TDB names hostile mobs - retail auto-start) | other zones 113 -> 104 | e1a7a431 |
| 2026-12-12 | pass 18 | kill credits TDB has (Scarlet Halls Rank and File, Pridewing Patriarch, Silithus Templars, Tortheldrin, Shao-Tien Subjugator); 66 hand-ins pass 17 missed (pet-battle trainers, Landfall dailies, Heroic Deeds, Proving Grounds, Noodle Time); Beastmaster's Hunt mounds + drops, Scrap Metal, Spirit Trap; APPROX 30271 Sha Can Awe, 32220/32526 Soul Surrender; parked: pet tamer battles (core has none), Tol Barad keep (battlefield off), 32338 | other zones 104 -> 93 (+ script summons seen, 16 cut), pets/Landfall/campaign 96 -> 65 | ea9484d0 |
| 2026-12-12 | pass 19 | unspawned kill / use targets from Wowhead pins (47 creatures, 7 crates): Landfall 32144 Under Pressure, 32148 Attack! Move!, 32150 Supply Block; Kun-Lai Korune 32378 / 32379 / 32384; Barrens 32372 De-Subjugation; 32336 The Handle; Korune + Ingoo quest drops | pets/Landfall/campaign 65 -> 56 (with pass 20) | 5c6638f0 |
| 2026-12-12 | pass 20 | Landfall (Horde) Daxil "The Gem" Oregrind spawned (32140 hand-in, 32141 giver); Energized Iron Ore Chunk object: template from TDB (was empty), loot, 6 spawns | (see pass 19) | 5c6638f0 |
| 2026-12-12 | pass 21 | first audit of the Firelands invasion / Argent Tournament / Darkmoon / no-category quests (623, 21 broken); APPROX Molten Front + Hyjal dailies: 4 by kills (29164, 29192, 29297, 29299), 6 story steps by reaching the place (29201, 29216, 29249, 29205, 29206, 29210); 6 promo / removed-event quests marked cut | new report EVENTS-MISC 21 -> 5 | 9dac596b |
| 2026-12-12 | pass 22 | Rise of the Zandalari (Stranglethorn, A + H, 18 quests): APPROX area credits (Fort Livingston, Digsite, Hardwrench Hideaway), walk-up (Bwemba, Grent in Mauti's lair), kills (Mauti, digsite zombies), adventurer click heals; first audit of holidays / legendary / Brawler's Guild categories (1799 quests) | new report HOLIDAY-OTHER 69 -> 51 | 9dac596b |
| 2026-12-12 | pass 23 | DBErrors.log + PrevQuest re-check: Taoshi 70320 hand-in flag (32296 Treasures of the Thunder King); 31833 Continue Your Training: Master Woo unlocked (prereq 31855 is cut) | - | 01e6ae58 |
| 2026-12-12 | pass 24 | hand-ins TDB names but nobody spawned (Wowhead pins): Sky Admiral Rogers (32451, 32452), Sezik Steampot (32197, 32199), Thrall in the Barrens (32319 Find Thrall!); APPROX 32156 It's Only Right: talk to a Fallen Shieldwall Soldier = dog tag | pets/Landfall/campaign 56 -> 50 | d3090b79 |
| 2026-12-12 | pass 25 | 32318 Regeneration Takes Time: 10 Summit Sprites / Sinister Needles spawned (Wowhead pins, z = measured ground) + Sturdy Needle drop; hand creature guid range 9200100-199 now full | pets/Landfall/campaign 50 -> 49 | ceac2ff4 |
| 2026-12-12 | pass 26 | APPROX dungeon quests by kills: 28852 Soften them Up (Grim Batol, no Red Drake: troggs + Twilight minions on foot), 30097 Archival Purposes (End Time: each Echo killed = archived) | other zones 93 -> 91 | b683124c |
| 2026-12-12 | pass 27 | Optional breadcrumbs everywhere (owner: "bounce around zones and start chains wherever"): a quest whose only missing prerequisites are breadcrumbs is offered, and the breadcrumbs are credited (XP + money) on accept; real kill/collect quests still gate. Core hook + `World/QuestBreadcrumbs`. Found at Fuselight (Ranira) | - | 114b169a |
| 2026-12-12 | 28 | Badlands 27885 Warden's Game / 27886 Sentinel's Game: puzzles unscripted (no pawns anywhere) -> using the slab again counts the game solved (tier 3) | - | c7794623 |
| 2026-12-13 | 29 | Badlands 27889 New Kargath: Rhea (46654) had only her first spot; second spawn at New Kargath (Wowhead pin, guid 9200199 - hand range 9200100-199 now full) | - | 1bc8f000 |
| 2026-12-13 | 30 | Badlands 27898 Rheastrasza's Gift: Rhea's SmartAI credited only 27769, so "Wait for Rhea" never came -> APPROX credit 46654 on accepting 27898 (no flight to the Hidden Clutch) | - | bd40daea |
| 2026-12-14 | 31 | Searing Gorge 27959 Lunk's Adventure: Spider Rider: Glassweb Spiders went immune at 50% for everyone and Lunk (a personal summon the spider's script cannot find) never rode -> keyed on the player: a hit from a quest holder makes the spider unkillable below 10%, at 50% it turns friendly, credits players in 40 yd and despawns; no quest = normal fight. APPROX (no ride). New `.arpg test npcnear`, `questcredit ... info`. Follow-up: a reset clears the 10% floor (spiders hit during the quest stayed unkillable after an evade) | - | 18ec02f6 + follow-up |
| 2026-12-15 | 32 | Searing Gorge 27983 Lunk's Adventure: Cranky Little Dwarfs: the Steamsmith's 50% vehicle chain could never find Lunk (personal summon) and Lunk was Defensive -> owner design: a hit from a quest holder stops at 20%, the dwarf stops fighting, the player's Lunk runs in, strikes once, it falls asleep, credit (player + group 40 yd), despawn; no quest = normal fight; both Lunks passive. New table `arpg_quest_weaken` (reusable) | - | 4246a8fe |
| 2026-12-16 | 33 | Unattended day run. "Use the item at the object" quests: near credit learns gameobjects (Honoring a Hero 8149 / 8150 at Uther's and Grom's monuments, Hallow's End Wickerman dousing 29377 / 29371); Solar Core 29211 (use spell missing from the client data -> SmartAI credit); Cheerful Worgen Spirit 46908 spawned for 27846; Rocco 29109 speak credit; Troll Citizens 25461 (APPROX); Lucien 27714 (APPROX). Audit sees more by default (playerbots C++ ids, unsourced summon spells, spell_area): Pandaria 17 -> 6, Classic 3 -> 1, Cata 7 -> 4 (strict counts) | strict | a53cfe2b |
| 2026-12-16 | 34 | Pass credits next to Elder Anli (30188 / 31810 / 31811), Windblade 30145, Chen 29952, Amber 29727, Harrison 27431; area credits Stormstout Brewery 29919 and Halfhill 30172; Swarming Serpent kills 25441; Cho Family Shrine 30485 / 31362 (near object); Wild Camel 28352; Champion / Superunique copies count for kill credit | - | a53cfe2b |
| 2026-12-16 | 35 | APPROX: Unyielding Fists trials 29984 / 29987 / 29989 (hit the stacks), What Lies Beneath 30827 (talk to Yalia), Tailgunner! 27905 (talk to Harrison, teleport to the landing), Need... Water... Badly... 29272 (credit on accept); Undersea Inflation 25218 (fill the balloon at an Air Source; broken TDB caster condition dropped); A Worthy Challenge x18 (kill the last boss, APPROX); A Growing Problem 13988 (reach Jerrik on the summit, APPROX); The Harmonic Ointment 32338 (The Blade hostile + drop); Mishka npcflag (29886). 270 more Wowhead-cut ids. Audit: battlefield / battleground C++ NPCs and choice rewards count (Tol Barad dailies, ICC rings were false positives) | Pandaria 6 -> 2, Cata 4 -> 2, other zones 90 -> 18 | a53cfe2b |
| 2026-12-16 | 36 | APPROX Twilight Skies 26388 (talk to Friz = fleet flight, teleport to Admiral Stonefist); Ever Watching From Above 24695 (the other three observation levers credit); APPROX Bloodlines 32192 (Korune Guardian kills free the elves), five campaign "find X" quests 32256 / 32351 / 32355 / 32363 / 32376 (walk up instead of the kite); APPROX Elemental Bonds 29328-29330 (the fight's enemies give the vision credits); backlog cleanup (31291 archaeology works, Badlands allies summoned, Gnomeregan training cut) | - | f0404b94 |
| 2026-12-16 | 37 | Quest-scripted monsters never become Champions (the copy entry had no SmartAI / weaken / near-credit rule: 1,378 creatures, e.g. Wild Camel, Troll Citizen, Glassweb Spider), computed at load in `Champions.cpp`; Stacked! 32139 (lumber piles credit); The Battle Must Go On 11537 / 11538 (banner on the Emissary's corpse) | - | 45d23137 |
| 2026-12-16 | 38 | Bixy Buzzsaw dailies 32236-32238 (Bixy x3 spawned + friendly, Bug Off sprayer near credit, 11 Faulty Valves with use credit, APPROX shards per spider kill); Darnassus Attacked? 32414 (Seamus talkable + portal, Jaina spawned), APPROX Tracking the Thieves 32460 (talk to Jaina); APPROX Insertion 32326 (Nazgrim talk = portal, Fanlyr spawned + ender link); What's in the Box? 32330 (5 Silvermoon NPCs spawned, talk / kill credits); APPROX Path of the Last Emperor 32816 (reach Cho on the summit); A Kind of Magic 32143 auto-submit; Keeper of the Rolls 9299-9304 cut | holiday-other 37 -> (re-audit) | 947c0111 |
| 2026-12-16 | 39 | APPROX The Head 32337 (Royal Finder talkable, Skiggit drops the Mallet Head), Legacy of the Korune 32379 (Sha-weavers drop the 3rd clue), Breath of Darkest Shadow 32401 / 32399 (boss kill = bell / Anduin credits); offered now: 33230 (Kairoz), 30615 (Kiryn), 6 battle-pet tutorial copies (Wowhead givers); pass 38 heights; 31 Wowhead-cut twins listed | (re-audit) | 947c0111 |
| 2026-12-16 | 40 | Wowhead scan of all 449 not-offered quests (151 cut, 298 live; 49 new cut ids): givers / hand-ins we have but never linked - Inkmaster dailies, Sky Admiral Rogers dailies, Fanlyr's Darnassus Mission / Victorious Return, battle-pet tutorial copies; pet trainers Grady Bannson, Naleen, Ansel Fincap spawned; **phases**: 67 of our spawns in phased areas (Landfall dailies incl. pass 38 Bixy / valves, pass 19 Krasarang targets, Dread Wastes objects) were phase 1 only = invisible to players on those quests, now 1+2+4 (new `check_spawn_phases.py`) | (re-audit) | e292a4f8 |
| 2026-12-16 | 41 | Seer Hao Pham Roo (32816 giver) phase 2 only with nothing granting it -> phase 1 added; Learn To Ride x12 (riding trainers give + take, Wowhead hand-ins); 28064 chain push gap (Oilfist); checks: quest NPCs hostile to their side (none to fix), quest NPCs only in phases nobody grants (old-world ones probably item-spell phases, backlog) | (re-audit) | 6dc827e0 |
| 2026-12-16 | 42 | Spirits of the Water 29894 (APPROX: reaching Bold Karasshi gives Lusshan + ceremony, both unspawned anywhere); High Priestess Jeklik 26812 auto-submit like its twin 26553; backlog: phase orphans checked (none real), Krasarang dailies + Ishi chain parked | - | d8ad8db2 |
| 2026-12-16 | 43 | TDB links check rerun: 22 hand-ins on spawned friendly NPCs (pet Level Up! x7, Monkey King The Handle / Head / Ointment, Stacked!, Burn Out!, Sentry Wards, Life Blood, Securing A Future, Uldum Eric / Baelog / Olaf / Amakkar / Jurrix / Gargal, Rockpool crate); Sally Fizzlefury questgiver flag (29703); lock check: Learning the Ropes 31548 / 31552 / 31556 offered by their trainers (unlocks On The Mend); chain push gaps: We Will Rock You 32142, The Horde Is Family 32320, On The Mend 31583, Got one! 31578, The Old Seer 32815, Ally of the Netherwing 10871, Novice Elreth 31148 started by the previous ender | - | bc4c29a4 |
| 2026-12-16 | 44 | De-Subjugation 32372 (Echo Isles): Thrall gives + takes it, Gul'tar the Subjugator spawned at his Wowhead pin (pass 19 had the Overseers / Subjugators only); new tool `check_quest_links.py` (tdb / locked / chain) | - | 64b2ed08 |
| 2026-12-16 | 45 | All Dead, All Dead 32127 (Horde, Krasarang ships): Captain Mulkey at his Wowhead pin on the Bomb Wagon deck (z 0.2); APPROX: Captain Brent the Black on the same deck (his own ship has no reference spawn) | - | (next commit) |

## Archived change folders (spec deltas not merged, by owner decision)
`openspec/changes/archive/2026-12-11-q2-tcpp-import`, `-q3-vehicle-quests`, `-q4-pandaria-quests`, `-q6-classic-quests`.
