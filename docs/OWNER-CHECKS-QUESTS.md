# Owner checks - quests (optional)

Moved out of `OWNER-CHECKS.md` on 2026-12-11 (owner: "unlikely I will play through all of them"). Every quest fix here is
already live and committed; nothing waits on these checks. If you meet one of these quests while playing and it does not work,
write it under its section (`> Result: no: what happened`) or just tell Claude the quest name. Newest on top.
How quest fixes are tracked: `docs/QUEST-FIXES.md`. Quests still broken: `docs/QUEST-BACKLOG.md`.

Approximations (`APPROX:` in the SQL) keep the quest's goal, NPCs and reward but replace a scripted scene or vehicle with
something simpler (walk up, kill, talk). They are listed in each pass section.

## DL. New 2027-01-02 - quest pass 58
1. **Return of the High Chief** (12069, Ranira): use the key at the Anub'ar Mechanism; Roanauk walks out, talks for about 40 s,
   the Under-King jumps down and can be fought; his husk appears where he dies. The key is used up; if the fight goes wrong,
   he stays in the square and can still be killed.
   > Result: yes, all worked (owner 2027-01-02, after 58c)
2. **Chains of the Anub'ar** (12064): a Tivax stands in the brazier hut the quest marker shows.
   > Result:

## DK. New 2026-12-29 - quest pass 57
1. **Eating Damnation** (9821, Ranira): 9 Enraged Crushers in the eastern hills the quest map marks, none floating or sunk in.
   > Result:

## DJ. New 2026-12-29 - upstream sync 5
1. **What's Mined Is Yours** (29930, Jade Forest): click the Jade Cart in Greenstone Quarry and ride it to Emperor's Omen.
   > Result:
2. **What Lies Beneath** (30827, Kun-Lai): light the totems, then ask Yalia Sagewhisper for the ritual and stay with her.
   > Result:
3. **Ain't Too Proud to Beg** (25598, Vashj'ir): Captain Samir gives directions; find him and Mack in the cave.
   > Result:

## DI. New 2026-12-29 - quest pass 56
1. **Survey the Land** (9991, Ranira): complete in the log again; hand it in to Altruis.
   > Result:

## DH. New 2026-12-28 - quest pass 55
1. **The Ring of Blood** (Nagrand; done for Ranira, so only with another character): when your pet lands the killing blow you
   still get the credit. **Mogor** drops at 1%, gets up again after a few seconds at full health, and the second kill counts.
   > Result:
2. **Survey the Land** (9991): talk to Altruis, choose "Ready to survey the land.", and the flight takes you round and gives credit.
   > Result:

## DG. New 2026-12-28 - upstream sync 4
1. **A Visit with Lorewalker Cho** (31130, Jade Forest): standing next to Cho no longer finishes it. Trim the tree, paint the wall
   and feed the birds at his house; each chore gives its credit when it ends.
   > Result:
2. **Sha Can Awe** (30271, Krasarang, Crane Wing): sha only count when they die within 15 yd of a Hopeless Monk or Acolyte.
   > Result:

## DF. New 2026-12-27 - quest pass 54 (live after the 22:39 restart)
1. **Disturbance at Umbrafen Lake** (Ranira): after logging in, "Umbrafen Lake Investigated" shows as complete in the quest log.
   Hand it in to Ysiel Windsinger, Cenarion Refuge.
   > Result:

## DE. New 2026-12-21 - quest pass 53 (live after the 00:41 restart)
1. **The Future of the Rockpool** hand-in: once the tadpoles are in the sea, hand the quest in at **Neptool** (Bloodwash
   Cavern), like the rest of the chain. Retail has no hand-in NPC (quest log only), so this is our choice.
   > Result:

## DD. New 2026-12-20 - quest pass 52 (live after the 01:11 restart)
1. **The Future of the Rockpool** (Blasted Lands, Bloodwash Cavern, APPROX), replaces DC (owner 2026-12-20: "clicking the
   chests does nothing, they don't follow me, there's no dialogue"). With the quest, **click** an Abandoned Bloodwash Crate:
   a crate appears and follows 2 yd behind you (the menu option "<Continue helping the Rockpool tadpoles.>" does the same).
   Walk / swim into The Forbidding Sea (the water west of the Red Reaches) -> tadpoles returned, the crate sinks. While one
   follows you, the crates offer no second one. Without the quest, or once it is complete, clicking opens the normal quest
   window (hand-in). Look: does the crate keep up, and follow into the water?
   > Result:
2. **Menus that never showed an option** (same cause as the crate: a data flag hid them), now visible: Slacking Laborer
   "Enough slacking!..." (27969 Make Yourself Useful, Hyjal / Twilight Highlands), Thordun Hammerblow "I'm ready. Let's go!"
   (27516), Siege Tank Commander "Here are some spare parts...".
   > Result:
## DB. New 2026-12-16 late - quest pass 50 (after the next restart)
1. **You Are Rakh'likh, Demon** (Blasted Lands): the Deathly Usher (north foot of the Rise of the Defiler) offers "I wish to face
   the Defiler." and teleports you to the top. Kill Razelikh = body destroyed. Then target **Loramus the Defiled** (next to
   Razelikh) and use the Stone Knife of Sealing within 10 yd = soul imprisoned. Hand in to Watcher Wazzik.
   > Result:

## DA. New 2026-12-16 evening - quest pass 49 (optional)
1. **Illycor** (Blasted Lands, Tainted Scar) no longer teleports you to Western Plaguelands mid-fight; he still casts Optic Link.
2. **Acidic / Bubbling Swamp Ooze** (Dustwallow Marsh) no longer send you to the Lost Isles (and no longer move your hearthstone).
> Result:

## CZ. New 2026-12-16 - quest pass 48 (optional)

- [ ] **The Darnassus Mission (32327, Alliance, Fanlyr Silverthorn):** walking into the Cenarion Enclave in Darnassus completes "Find the Cenarion Enclave".

## CY. New 2026-12-16 - quest pass 47 (optional)

- [ ] **Another One Bites the Dust (32128, Horde, Krasarang) - APPROX:** on the ship with the Bomb Wagons (-2505, 2240; same deck as pass 45's captains) click a Powder Magazine: both ammunition steps (Valor's Edge, The Defiant) complete. Retail has one magazine set per ship.

## CX. New 2026-12-16 - quest pass 46 (optional)

- [ ] **Ruins of Ogudei dailies (Krasarang, south of Hilda Hornswaggle / Kaelis Sunsoar) - APPROX:** new camps at the only Wowhead pins: Reliquary (Blood Knights, Mages, Commander, Scout) at -692, -933; Spiritbound Brutalizers at -692, -990; Spiritbound Arcanists at -610, -1008; Troubled Slave Spirits on the ledge at -635, -961 (z 68-75). Check nobody floats / sits in a wall. Eviction Notice (any 10 Reliquary), Oi Ain't Afraid o' No Ghosts! (12 Spiritbound), Shackles of the Past / We're Not Monsters! (14 spirits). Retail frees the spirits with an interaction; here you kill them.

## CW. New 2026-12-16 - quest pass 45 (optional)

- [ ] **All Dead, All Dead (32127, Horde, Krasarang) - APPROX:** Captain Mulkey and Captain Brent the Black now stand on the Alliance ship with the Bomb Wagons / Powder Magazines off the southern shore (-2500, 2246). Check they stand on the deck at z 0.2 (the height map cannot see the ship) and not in the water. Retail has Brent on a second ship 120 yd north.

## CV. New 2026-12-16 - quest pass 44 (optional)

- [ ] **De-Subjugation (32372, Horde, Echo Isles):** after The Horde Is Family, Thrall offers it; kill 10 Kor'kron Overseers, 5 Subjugators and Gul'tar the Subjugator (new spawn at -1319.8, -5604.3, near the Overseers; eyeball his z), hand in to Thrall.

## CU. New 2026-12-16 - quest pass 43 (optional)

- [ ] **Pet battle tutorial (Alliance trainers Grady Bannson / Valeena / Lehna):** "Learning the Ropes" is now offered by them; after it, "On The Mend" and "Level Up!" follow, and Level Up! can be handed in to the trainer (was log-only).
- [ ] **Hand-ins added (data links only):** Uldum mercenaries (Eric / Baelog / Olaf, Amakkar / Jurrix / Gargal), Krasarang Stacked! (Zino), Burn Out! (Sully), The Monkey King quests, Life Blood (Lor'themar), Securing A Future (Jaina). Most were already completable from the log; now the NPC shows the "?" too.
- [ ] **Chain follow-ups now offered:** after Send A Message, Sky Admiral Rogers offers We Will Rock You; after Find Thrall!, Thrall offers The Horde Is Family; after The Warchief and the Darkness, Lorewalker Cho offers The Old Seer (to Seer Hao Pham Roo).
- [ ] **Barrel of Monkies (29703):** Sally Fizzlefury (Jade Forest) should show the turn-in "?".

## CT. New 2026-12-16 - quest pass 42 (optional)

- [ ] **Spirits of the Water (29894, Krasarang, Pearlfin Village) - APPROX:** take it from Pearlkeeper Fujin, walk up to Bold Karasshi right next to him: both steps (speak to Elder Lusshan, witness the ceremony) complete at once. Retail has a waterspeaking ceremony with Lusshan and Rassharom; neither NPC has a spawn anywhere.
- [ ] **High Priestess Jeklik (26812, Zul'Gurub entrance):** completable from the quest log once Jeklik is down (no hand-in NPC exists).

## CS. New 2026-12-16 - quest pass 41 (optional)
1. **Path of the Last Emperor 32816** (Kun-Lai): Seer Hao Pham Roo, who gives it, stood in a phase nobody gets (invisible);
   now visible. Look: is he there (south of the summit path), and does the summit (Lorewalker Cho) complete the quest?
2. **Learn To Ride** (level 20, one per race): your race's riding trainer offers and takes it.
3. **Welcome to the Brotherhood 28064** (Searing Gorge): Overseer Oilfist offers it after the quest before it.
> Result:

## CR. New 2026-12-16 - quest pass 40 (optional)
1. **Newly offered (Wowhead giver was spawned but not linked):** Inkmaster Jo Po / Glenzu Inscription dailies (Set in Jade,
   A Tribute to the Dead, Incarnadine Ink); Sky Admiral Rogers' Lion's Landing dailies Hammer to Fall and The Only Good
   Goblin...; Fanlyr Silverthorn in Darnassus now gives The Darnassus Mission and Victorious Return (Horde, after Insertion);
   battle-pet tutorial copies from Valeena, Lehna, Will Larsons and Jarson Everlong.
2. **Battle-pet trainers spawned:** Grady Bannson (Kharanos), Naleen (Bloodhoof Village), Ansel Fincap (Brill) with their
   race's tutorial quests. Look: does each stand on the ground?
3. **Landfall phasing fix:** once Domination Point / Lion's Landing is done you are in the Landfall phase; our added NPCs and
   objects there (Bixy, Faulty Valves, Daxil, Sky Admiral Rogers, Sezik, ore chunks, supply crates, Krasarang targets) and the
   Dread Wastes quest objects were outside that phase, so you could not see them. If one of them is still missing for you,
   say which.
> Result:

## CQ. New 2026-12-16 - quest pass 39 (optional)
1. **APPROX Operation Shieldwall items:** The Head 32337 - the Royal Finder can be talked to now, and Skiggit (the virmen in the
   hollow) drops the Mallet Head; Legacy of the Korune 32379 - the Korune Sha-weavers also drop the third clue.
2. **APPROX Breath of Darkest Shadow** (the Divine Bell fight in Kun-Lai): Alliance 32401 - killing the Incarnation of Hatred
   counts for Ishi and the Bell; Horde 32399 - killing Blademaster Ishi also counts as Anduin defeated (Anduin can't be hit).
3. **Newly offered:** A Flash of Bronze... 33230 (Horde Timeless Isle intro) from Kairoz after A Timeless Tour; A Zandalari
   Troll? 30615 (Horde, Kun-Lai) from Shademaster Kiryn (unlocks Pandaren Prisoners); the pet-battle tutorial copies Got one! /
   On The Mend from Lehna, Jarson Everlong, Matty and Narzak.
4. Pass 38 spawn heights fixed: Bixy by the spider cave and three Faulty Valves (one floated 5 yd).
> Result:

## CP. New 2026-12-16 morning - quest pass 38 (optional)
1. **Bixy Buzzsaw dailies** (Horde, Krasarang, Gearslip's Gusher south of Domination Point): Bixy now stands in three spots,
   one per daily, and is friendly. *Bug Off! 32236*: use the Bug Off Sprayer next to an Agitated Shale Spider (counts as
   sprayed); APPROX: each spider killed counts as 3 Shale Shards (the shards never spawn). *Precious Resource 32237*: 11
   Faulty Valves around the Gusher; each one used counts once and comes back after 60 s. *Universal Remote-Explode 32238*:
   kill (or blow up) Shieldwall Mecha-Pounders. Look: is each Bixy and each valve on the ground (not floating / buried)?
2. **Darnassus Attacked? 32414** (Alliance, Lion's Landing): Seamus Goldenkicks can be talked to now; with the quest he ports
   you to Darnassus, where Lady Jaina stands (she was missing). *Tracking the Thieves 32460*: APPROX - talking to Jaina with
   the quest counts (no arcane trail to follow).
3. **A Kind of Magic 32143** (Alliance, Tinkmaster Overspark): nobody takes it in; complete it from the quest log once the
   three Scout-o-Meters are done.
4. **Insertion 32326** (Horde, General Nazgrim): APPROX - talking to Nazgrim with the quest counts as "took the portal" and
   sends you to Darnassus, next to Fanlyr Silverthorn (hand-in, was missing). Sentinels may attack you there, as on retail.
5. **What's in the Box? 32330** (Horde, Lor'themar in Silvermoon): Aethas, Rommath, the Concentrated Sha, the Arcanis
   Mechanica and the hand-in Lor'themar were all missing; now spawned in Silvermoon at the Wowhead pins (two floors). Talk to
   Aethas and Rommath, kill the Sha (APPROX: "contain" = kill), talk to the Mechanica. Look: does each stand on its floor
   (not inside a wall / under the floor)?
> Result:

## CO. New 2026-12-16 morning - quest pass 37 (optional)
1. **Quest monsters stay plain:** monsters with a quest rule (spell-hit credit, weaken-at-20%, use-item-near) no longer roll as
   Champions, because the Champion copy lost the rule (e.g. a Champion Wild Camel ignored the quest item). About 1,400 of
   ~26,000 Champion-eligible monster types; camps pick another monster. Say so if you would rather keep them as Champions.
   > Result: owner 2026-12-16: keep the exclusion (options were: Champion copies keep quest scripts, or undo).
2. **Stacked! 32139** (Horde, Domination Point): each Domination Point Lumber pile picked up counts (9 needed).
> Result:

## CN. New 2026-12-16 morning - quest pass 36 (optional)
1. **Twilight Skies 26388** (Horde, Azshara rocketway tower): after accepting, talk to Friz Groundspin again = you flew with the
   fleet and land next to Admiral Stonefist outside Dragonmaw Port (APPROX, no zeppelin). Look: do you land on the ship / deck
   where Stonefist stands (z 10), or fall into the water?
2. **Ever Watching From Above 24695** (Un'Goro, Nablya): each of the four levers counts its observation when pulled.
3. **APPROX campaign (level 90):** Bloodlines 32192 - each Korune Guardian killed in the Ruins of Korune frees one blood elf
   (the Korune Wardens are not spawned); Rise Of An Empire 32256, Echoes of Thunder 32351, The Harmonic Mallet 32355, The
   Kun-Lai Expedition 32363, To the Valley! 32376 - walking up to the person you are sent to counts (fly there yourself, no kite).
4. **APPROX Elemental Bonds** (Thrall / Aggra, 85): Desire - kill a Vortex of Longing (Thrall) and Tides of Longing (Aggra) at
   the Abyssal Breach; Patience - kill a Corestone of Patience; Fury - kill Flames of Fury at Aggra's totems. No visions.
> Result:

## CM. New 2026-12-16 - quest passes 33-35 (unattended day run, optional)
1. **Spawn to eyeball:** Cheerful Worgen Spirit (46908, Darkmoon-style ghost for 27846) at Nordrassil (10041, 2119, 1330),
   Hyjal - standing on the ground, not floating? Three stacks (bamboo / planks / stone) stand on the trial stacks next to Master
   Bruised Paw, Kun-Lai Summit (254, 1962) - visible, and not doubled oddly with the stack objects?
2. **Use the item at the object** (real fixes): Honoring a Hero 8149 / 8150 (tribute at Uther's Tomb / Grom's Monument, the quest
   completes at once), Hallow's End Wickerman dousing 29377 / 29371, Undersea Inflation 25218 (use Sambino's balloon in an Air
   Source bubble stream), Cho Family Shrine 30485 / 31362.
3. **APPROX** (simpler than retail, same goal and reward):
   - **Unyielding Fists trials 29984 / 29987 / 29989**: hit the matching stack (bamboo 3x, planks 4x, stone 5x) instead of the
     timed strike button.
   - **What Lies Beneath 30827**: talk to Yalia Sagewhisper ("Speak to Yalia"), light the three totems, talk to her again =
     ritual done (no ceremony).
   - **Tailgunner! 27905**: talk to Harrison Jones on the Obelisk of the Sun after accepting = escaped; you are teleported to the
     other Harrison at the landing (no bomber, no tail gun).
   - **A Growing Problem 13988** (Northern Barrens): reaching Jerrik Highmountain on Thunderhead Summit = eyes taken there.
   - **Need... Water... Badly... 29272**: accepting from Anren counts the escort (no walk).
   - **A Worthy Challenge** (Challengers Wuli / Soong, 9 MoP dungeons): killing the dungeon's last boss on any difficulty counts
     (no Challenge Mode); Shado-Pan Monastery counts the Sha of Violence, because Taran Zhu yields instead of dying.
4. **Zen Healing 29886**: Mishka (Pearlfin Village) now takes the quest (she had no quest-giver flag).
5. **The Harmonic Ointment 32338**: The Blade (Kun-Lai / Townlong wall, 3255, 3493) is hostile again and drops the Ointment.
   - **Trollin' For Volunteers 25461**: recruit 5 citizens, then walk up to Champion Uru'zin = 5 delivered.
   - **27714 (Lucien)**: talking to Lucien gives the steps the retail script plays.
   - **Pass / area credits** (walk up = done): Elder Anli 30188 / 31810 / 31811, Windblade 30145, Chen 29952, Amber 29727,
     Harrison 27431, Stormstout Brewery 29919, Halfhill 30172.
> Result:

## CL. New 2026-12-12 afternoon - quest pass 27: lead-in quests (breadcrumbs) are optional everywhere
A quest whose only missing prerequisites are "go talk to X" lead-ins is offered anyway; accepting it credits the lead-ins
(chat line "Skipped lead-in quest credited: ...", with their XP and money). Kill / collect quests still gate their follow-ups.
1. Go to a zone's hub without its lead-in quest (e.g. a new character straight to Fuselight, Badlands: Dolph Blastus offers
   "Easily Swayed"). Accept it: two "Skipped lead-in" lines appear.
> Result:

## CJ. New 2026-12-12 morning - quest pass 26: two dungeon quests (optional)
APPROX: **Grim Batol 28852 Soften them Up** - kill troggs and Twilight minions yourself (no Red Drake ride);
**End Time 30097 Archival Purposes** - each Echo boss you kill counts as archived.

## CI. New 2026-12-12 morning - quest pass 24: missing hand-in NPCs (optional)
1. **Sky Admiral Rogers** (Alliance Landfall, 32451 / 32452) stands next to the Sky Marshal at (-2583, 2179) - that spot is over
   the sea at z 0 like the Sky Marshal: is there a ship deck, or is he standing in the water?
2. **Sezik Steampot** (Horde Domination Point, 32197 / 32199) and **Thrall** (Northern Barrens rebels' camp, 32319 Find Thrall!).
3. **APPROX 32156 It's Only Right** (Horde): talk to a Fallen Shieldwall Soldier = his dog tag, the body goes.
4. **Pass 25, Horde campaign 32318 Regeneration Takes Time:** Summit Sprites / Sinister Needles in the mountains around
   (1700-1890, -380..85) drop Sturdy Needles. Placed on measured ground of steep slopes: any stuck in rock?

## CH. New 2026-12-12 morning - quest pass 23 (optional)
1. **Monk (Nordisha):** Master Hight on the Peak of Serenity now offers 31833 Continue Your Training: Master Woo (its
   prerequisite was a cut quest).
2. **Isle of Thunder:** you can hand in 32296 Treasures of the Thunder King to Taoshi.

## CG. New 2026-12-12 morning - quest pass 22: Rise of the Zandalari, Stranglethorn (optional, level 85)
All APPROX (Bwemba's scenes are not scripted): Bwemba's Spirit = walk up to Bwemba at Zul'Gurub's gate; Spirits Are With Us =
reach Fort Livingston; Serpents and Poison = click the poisoned adventurers at the fort (the same one may count again);
Follow That Cat = reach Grent in Mauti's lair; Mauti = kill Mauti; To the Digsite / Hardwrench Hideaway and Bad Supplies =
reach the place; Voodoo Zombies = put down the zombie survivors. Worth one try: does clicking an adventurer count?

## CF. New 2026-12-12 morning - quest pass 21: Firelands invasion dailies (optional, level 85)
All APPROX (the retail scenes are not scripted here):
1. **Molten Front story:** 29201 / 29216 complete when you reach Malfurion's Breach (29249 Planting Season too); 29205 at
   the Forlorn Spire; 29206 at the Molten Flow; 29210 counts reaching the Igneous Depths (the 8 runes stay).
2. **Dailies by kills:** 29164 Perfecting Your Howl (invaders in Hyjal's Regrowth), 29192 The Wardens are Watching and
   29297 Bye Bye Burdy (Druids of the Flame), 29299 Some Like It Hot (Emberspit Scorpions).

## CE. New 2026-12-12 morning - quest pass 19: targets that were never spawned (optional)
Placed from Wowhead's map pins (z checked against the ground, spots in water / on cliff edges dropped). Look for floating /
sunken ones:
1. **Krasarang Landfall:** Horde Supply Crates (Alliance 32144 Under Pressure, 7), Dominance Shamans (32148 Attack! Move!, 9),
   Domination Point Supply Carts (32150 Supply Block, 8).
2. **Kun-Lai, Korune ruins (~3600, 1300):** Korune Sha-weavers (32378 Clearing a Path, 7), Mutilators (5), Shan Kien
   (32384, next to Fanlyr Silverthorn); the Orders / Sealed Artifact drop (32379; the third item, Legacy of the Korune, still
   has no source).
3. **Northern Barrens:** Kor'kron Overseers / Subjugators (Horde rebels 32372 De-Subjugation).
4. **Krasarang:** Chief Ingoo Ingoo XVII drops the Mallet Handle (32336).
5. **Landfall (Horde), pass 20:** Daxil "The Gem" Oregrind stands by the Refining Specialist (-2052, 1889): 32140 Work
   Order: Iron hand-in, 32141 Power Metal; the Energized Iron Ore Chunks (6, small rocks) can be opened by anyone.

## CD. New 2026-12-12 night - quest pass 18: kill credits, hand-ins, Landfall drops (optional)
1. **Scarlet Halls 31490 / 31495 Rank and File:** every Scarlet crusader in the dungeon counts now (was: nothing did).
2. **Battle-pet trainers** (Julia Stevens, Zunta, ... Audrey Burnhep, Varzok, Sara Finkleswitch): you can now *hand in*
   Learning the Ropes / On The Mend / Got one! and the "Battle Pet Tamers" quests there.
3. **Krasarang Landfall dailies:** hand-ins at the hub NPCs; Beastmaster's Hunt: the three Mounds of Dirt are spawned
   (look: on the ground, not floating? Crane -2048,1110 / Tiger -1292,2339 / Crab -1320,201) and the beasts drop the items.
   Jungle Shredders drop Scrap Metal (32446).
4. **APPROX Krasarang 30271 Sha Can Awe:** every Haunt / Incarnation of Despair you kill counts as a monk inspired.
5. **APPROX Isle of Thunder 32220 / 32526 Soul Surrender:** talk to a captive scout in the crypts = rescued, it leaves.

## CB. New 2026-12-12 night - quest pass 17: givers / hand-ins from TrinityCore (optional)
133 quest links that TrinityCore has and we lacked, all on NPCs that stand in our world. Worth a look:
1. **Battle pets:** the pet trainers (e.g. Julia Stevens / Zunta, Audrey Burnhep / Varzok) offer Learning the Ropes, Got one!,
   On The Mend, Level Up!, Battle Pet Tamers: <continent>, Beasts of Fable. Before none of them were offered.
2. **Krasarang Landfall (90):** Lion's Landing / Domination Point dailies are offered by their NPCs. All at once, not the
   retail rotation.
3. **Landfall (Horde): Zino "The Shredder" Quickchop** (32139 Stacked!) is friendly now (he had the monster faction) - can you talk to him?
4. **Horde 29612 The Art of War (Orgrimmar, General Nazgrim):** the Horde start to Pandaria.
5. **Tempest Keep dungeons (Mechanar / Botanica):** hand in 29658 / 29667 / 29669 at A'dal in Shattrath.
6. Proving Grounds, Heroic Deeds, Noodle Time (Nomi), Monkey King steps, A Return to Krasarang.

**Question (Tol Barad dailies, 24 quests, level 85):** the keep quest givers (Commander Stevens, Sergeant Parker, Commander
Zanoth, ...) are spawned by the core's Tol Barad battlefield, which is off (`TolBarad.Enable = 0` in worldserver.conf).
Options: (a) turn it on - a PvP battle every 150 min, keep owner flips with the result; (b) Claude spawns the 8 givers
statically in the keep courtyard, all dailies always offered; (c) leave it. Answer here: `> Result: a/b/c`.

## CA. New 2026-12-12 night - quest pass 16: quest NPCs you could not talk to (optional)
These were hostile monsters (red) in our data but friendly in TrinityCore's:
1. **Pandaren Spirit pet tamers** (Flowing / Burning / Thundering / Whispering): you can talk to them and take / hand in their quests. (Correction 2026-12-12: battles against tamers are not in the core, only wild pet battles - see QUEST-BACKLOG "Pet battle tamers".)
2. **Lorewalker Cho (Timeless Isle, 33138 Why Do We Fight?)**, **Ben of the Booming Voice (32684 / 32685)**,
   **Scout Captain Daelin (32587, Forge Ahead! 32724)**, **Lor'themar Theron at the Ruins of Korune (32378 / 32379 / 32384)**.
3. **Card Trader Leila (Brawler's Guild, Horde):** friendly, with the card-trader script her Alliance twin Ami has.
4. **Grundig Darkcloud (Stonetalon, 25847 / 25848 / 25851)**, **Lord Banehollow** (hand-in).
5. **32248 A Little Patience (Alliance campaign):** hand it in to King Varian Wrynn.
6. **Kill targets that were friendly:** Sra'thik Subjugates (Dread Wastes, 31609 / 31211), Eddy + Fizzy Yellow Alemental
   (30078 Cleaning House), Osul Treelauncher (30991 Do a Barrel Roll!) can be attacked now.
7. **10944 The Secret Compromised (Serpentshrine Cavern):** Seer Olum (pass 7 spawn) was never loaded (wrong difficulty mask); fixed.

## BZ. New 2026-12-12 night - quest pass 15: capitals and dungeons audited (optional)
1. **Blackrock Depths, Alliance:** Prospector Seymour (where Razal'blade stands for the Horde) takes 27568 Infiltrating
   Shadowforge City and offers 27569 Dark Iron Tacticians.
2. **26830 Traitor's Bait (Orgrimmar, APPROX):** talk to Sauranok the Mystic with the quest; it completes (no unmasking fight).
3. **30105 The Twilight Prophet (Hour of Twilight, APPROX):** killing Archbishop Benedictus completes it.
4. **25153 Bael'dun Rescue (Southern Barrens):** every Bael'dun Survivor can now be clicked (talk = rescued); before only one could.
   **4295 Rocknot's Ale (BRD):** Private Rocknot can be clicked to hand in.
5. Note: Uldaman / BRD / Shadowfang / Hellfire dungeon quest NPCs for the Alliance looked missing in the audit, but the
   instance scripts turn the Horde NPCs into them when an Alliance group enters - nothing to fix.

## BY. New 2026-12-12 night - quest pass 14: pushes we did not have (optional)
1. **Monk only - The Peak of Serenity - Continue Your Training (levels 40/50/60/70/80, Complete at 90):** any monk trainer
   (capitals, Wandering Isle) or Master Hight now offers it; it unlocks the Peak's "Continue Your Training: Master X" quests.
2. **30587 Yakity Yak, 30596 A Zandalari Troll? (Kun-Lai), 32461 The Order of the Cloud Serpent:** offered by the NPC you hand
   them in to (Lao Muskpaw, Mishka, Instructor Skythorn) - retail pushed them on entering the area / looting.
3. **30317 Water, Water Everywhere (Farmer Fung daily, APPROX):** no kite: walk up to Wing Nga in Halfhill with the quest = all 35 spots watered.
4. **30534 A Second Hand (Tillers Shrine, APPROX):** talk to any Tiller you are Best Friend with while you have the quest.
5. **Chain follow-ups that never popped up:** 32335 The Greatest Prank (The Monkey King), 13825 Clamlette Surprise (Dirge,
   Gadgetzan), 27636 Just You and Mathias (Mathias Shaw, Twilight Highlands): the NPC who takes the previous quest now offers the next.
6. **Learning the Ropes (battle-pet tutorial):** winning a wild pet battle now completes it (before: nothing counted). Also
   **13826 Nat Pagle, Angler Extreme:** Nat Pagle (Dustwallow Marsh) offers it.
7. **28126 Dousing the Flames of Protection (Felwood), 24573 Honoring the Dead (Southern Barrens):** no longer locked behind a
   quest Blizzard removed; their giver offers them at level.
8. **32683 So You Want to Be a Blacksmith... (Vale, Cullen Hammerbrow), 31679 Extending Our Coverage (Dread Wastes, Zer'ik):**
   the NPC had no quest-giver flag, so the quest never showed; now it does.

## BX. New 2026-12-11 morning - quest passes 11-13: simple scripts + approximations (optional)
"APPROX" = a simpler stand-in for a scripted scene we do not have; the goal, NPCs and reward are the real ones.
1. **26971 The Binding (Deepholm):** accept it from Earthcaller Torunscar; High Priestess Lorthuna appears ~27 yd south. Kill her.
   If she does not show up: abandon + accept again (she despawns 2 min after a fight).
2. **26193 Defending the Rift (Abyssal Depths):** Captain Taylor now stands next to Hydrius (underwater, z from Hydrius). Hand in there.
3. **11022 Speak with Mog'dorg (Blade's Edge):** a friendly Bladespire Supplicant stands at the Circle of Blood (pin, terrain z) and offers it.
4. **10168 What the Soul Sees (Auchenai Crypts):** D'ore stands 8 yd behind Exarch Maladaar's spot (the boss script summoned him at 0,0,0).
5. **10911 Fire At Will! (Blade's Edge):** no cannon: walk within 30 yd of the South and the North Warp-Gate.
6. **12270 Shred the Alliance (Grizzly Hills):** no driving: walk up to 3 different Broken-down Shredders.
7. **25949 Blood and Thunder! (Kelp'thar):** kill one Zin'jatar Raider on the Immortal Coil.
8. **28043 How to Maim Your Dragon (Twilight Highlands):** kill a Highland / Baited Black Drake at the roost.
9. **27715 The Day that Deathwing Came: What Really Happened (Badlands):** just talk to Martek with the quest.
10. **26629 Seeing Where Your Loyalties Lie (Booty Bay):** talk to Fleet Master Seahorn with the quest; he hands you his "head".
11. **28486 Salhet's Gambit (Uldum):** no escort: walk up to Sunwatcher's Ridge (~200 yd from Salhet, where the Ramkahen Marksmen stand).
12. **Not a Bug (Icecrown, x4):** gather the Dark Matter with the rod as usual, then walk up to the Dark Messenger at Aldur'thar.
13. **Tirion's Gambit (Icecrown, 13364 / 13403):** no scene: reach the Cathedral of Darkness with the quest, then hand in to Tirion.
14. **28598 Aiming High (Twilight Highlands):** no cannon ride: talk to Fargo Flintlocke with the quest; it completes.
15. **28622 Three if by Air (Uldum):** real fix: use Harrison's Signal Flares at each of the three spots on the Temple of Uldum.
16. **29726 SI:7 Report: Hostile Natives (Jade Forest, pass 12):** talking to Little Lu gives the Suspicious Jade Statue step.
17. **29898 Sacred Waters (Jade Forest, pass 12):** walk down to the pool at the bottom of the Den of Sorrow (where the green Emerald Fenflies hover); all four waters count.
18. **14018 He Who Would Be Forgiven (Ashenvale, Alliance, pass 12):** Pelturas Whitemoon now offers it; hand in to Avrus Illwhisper.
19. **Area-pushed kill quests (pass 13):** the hand-in NPC now offers them too: Claim Korthun's End (Jorlan Trueblade) / Secure Seabrush
    (Blood Guard Toldrek) in the Abyssal Depths; Circle the Wagons... er, Boats (Jinky Twizzlefixxit / Razzeric) in Thousand Needles.
20. Not changed, the audit was wrong: 10565 Stones of Vekh'nir (the crystal changes itself at the circle) and 12516 Too Much of a
    Good Thing (throw the Mojo at the Prophet of Sseratus; he turns into the Muddled Prophet). Say if either does not work.
> Result:

## BW. New 2026-12-11 night - quest passes 7-10 (Cataclysm, Northrend, Outland, old world; optional)
Any you happen to pass. New spawns from TrinityCore coordinates: look whether they stand on the ground.
1. Deepholm, Temple of Earth: **Therazane** (gives 26709 The Stone Throne) and **Maruut Stonebinder** (hands in 26833, gives 26875).
2. Serpentshrine Cavern entrance (Zangarmarsh, under the pumping station): **Seer Olum** gives 10944 The Secret Compromised.
3. Southern Barrens, 24591 Changing of the Gar'dul: walk up the northern tower to Gar'dul = both objectives; hand in to Warlord Bloodhilt there.
4. Zul'Drak 12557 Lab Work: clicking Amberseed / Chilled Serpent Mucus now counts. Twilight Highlands 27646 Finding Beak: entering Dunwald Hovel gives all three searches.
5. Using the quest item now gives the objective: 13988 Tonga's Totem (N. Barrens), 27669 Orbs of the Stars (Uldum), 26377 Jade Crystal Cluster (Deepholm).
6. Pass 8 (talk / reach / click instead of the missing scripted scene):
   - Uldum: 27969 Make Yourself Useful = pick "Enough slacking!" on a Slacking Laborer (6x, each walks off); 28267 Firing Squad = talk to Schnottz; 27778 = walk up to the Wibson Mainframe on the M.A.C. Diver; 27511 = enter the Chamber of the Stars.
   - Twilight Highlands: 27516 = Thordun's "I'm ready. Let's go!" (then fly to Highbank yourself); 28378 = talk to Fanny Thundermar; 28413 = talk to Russell Brower again after accepting; 28409 / 28864 caravans = ride back into Kirthaven / Thundermar.
   - Hyjal: 25334 = talk to Farseer Gadra; 25514 = click the second Rod of Subjugation. Vashj'ir: 26219 / 26221 = reach Darkbreak Cove; 25587 = reach Smuggler's Scar.
   - Barrens: 13975 = reach the Crossroads; 29109 = reach Dreadmist Peak.
7. Pass 9 (vehicle quests on foot): Icecrown 13264 / 13276 / 13288 / 13289 That's Abominable! = kill Icy Ghouls / Vicious Geists; Storm Peaks 13003 = kill a Wild Wyrm; Dragonblight 12326 Steamtank Surprise = walk up to 6 Plague Wagons, then into Wintergarde Mausoleum; Uldum 28497 = each Schnottz Infantryman counts 5, 27990 = kill 7 Decrepit Watchers then talk to Schnottz; Deepholm 26154 = first Twilight Devotee kill counts as "possessed"; Un'Goro 24695 = the gorilla lever counts. Borean Tundra 11595 The Defense of Warsong Hold now offered by Saurfang (Horde).
8. Pass 10: no hand-in anywhere, so these now complete from the quest log (popup when done): Kodocaller's Horn (Burning Steppes), High Priestess Jeklik (Cape of Stranglethorn), The Fallen Guardian (Hyjal), Dirty Birds (Uldum), Screechy Keen (Winterspring). If the popup does not show, delete the client's Cache folder once. Also: 27468 Siege Tank Rescue = commander's line, then stay by the tank; 27622 = click a Salvageable Shredder and stay by it; 25951 = reach Quel'Dormir Terrace; 26388 Twilight Skies = reach Dragonmaw Port; 29111 = talk to Nagala, then reach the Mor'shan Rampart.
> Result:

## BS. New 2026-12-10 morning - Outland / Northrend / Cataclysm quest pass (q6; after the 05:17 rebuild)
Simplified versions; try them when an alt gets there:
- **Outland:** Arzeth's Demise (kill Arzeth the Merciless), The Fel and the Furious (Deathforged Infernal kill = 3 of 60, no Fel
  Reaver), Ride the Lightning (Scalewing Serpent kill = 3 strikes), Dissension Amongst the Ranks (Crazed Colossus kills, no
  disguise), On Spirit's Wings (walk near a Bloodmaul Taskmaster / Soothsayer), Getting Down to Business (Essence Gatherer near
  a Nether Drake / Dragon).
- **Northrend:** From Their Corpses, Rise! / Leave Our Mark (item on corpses), Hah... You're Not So Big Now!, The Perfect
  Dissemblance, The Denouncement (item on the NPC), Lab Work (open the maggot / batwing containers).
- **Scouting (pass 5):** in Vashj'ir, A Better Vantage / Gauging Success / Visions of the Past count when you enter Quel'Dormir
  Gardens / Nar'shola Terrace / Quel'Dormir Temple; Twilight Highlands Finding Beak: entering Dunwald Hovel finds the two cellars;
  Through the Troll Hole / Plunging Into Zul'Gurub: entering Zul'Gurub counts (Zanzil's Portal not scripted).
- **Cataclysm:** Decompression (Breathstone near a prisoner), Slave Labor (rope near a miner), Fallen But Not Forgotten (talk to
  a volunteer: they leave), Insurrection (talk to a Dragonmaw worker / merchant), Emergency Aid (talk to Gregor), Unlimited
  Potential (Cavorting Pygmy kills).

## BR. New 2026-12-10 early morning - old-world quest pass 1 (q6-classic-quests; after the 04:08 rebuild)
Simplified versions (retail scenes not scripted here); worth a look when an alt passes by:
- **Darkshore, Leave No Tracks / Stepping Up Surveillance:** just reach The Master's Glaive with the quest (no panther disguise).
- **Un'Goro, Toxic Tolerance:** each Venomhide Ravasaur kill counts 2 of the 20 splashes.
- **Azshara, The Offering to Azshara:** kill a Darkscale Priestess. **Furien's Footsteps / Elune's Gifts:** open the Cup of Elune.
- **Hillsbrad, When Death is Not Enough:** Alliance Laborer kills count (no Val'kyr). **Silverpine, Rise, Forsaken:** Hillsbrad
  Refugee kills on Fenris Isle count.
- **Southern Barrens, Desolation Hold Inspection:** talk to Warlord Gar'dul. **Sabotage!:** walk up to the artillery shell at Bael'dun.
- **Pass 2 (after the 04:29 rebuild):** Darkshore **Twice Removed** (Petrified Root on a dead Darkscale Scout), **A New Home**
  (use the Murloc Manor Maker at Groff's flag), **In Defense of Darkshore** (walk up to 8 bears / moonstalkers / deer, no
  hippogryph); Southern Barrens **Clap 'Em In Irons** (manacles near a Taurajo Looter), **Bael'dun Rescue** (talk to a survivor:
  they leave); Winterspring cub **Smoked Meat** / **Cat Toy**; Ashenvale **Stopping the Rituals**: 12 Ritual Gems spawned from
  Wowhead pins - check they sit on the ground.

## BQ. New 2026-12-10 night - quest pass 6 (after the 03:13 rebuild)
- **"Speak to X" objectives now count when you open the NPC** (gossip or quest window). Before, the core only counted them from
  a spell click. If a "speak to" quest still does not tick, tell me the quest.
- **The Poisoned Mind / Dark Skies (Dread Wastes, Xaril):** no flight on Xaril. Talk to him, then kill mantid anywhere in the
  Dread Wastes (each kill counts 5 of the 200, so about 40) and 3 grown kunchong / Dread Behemoths. Too grindy or too quick?
- **Bind the Glamour (Chief Rikkitun):** talking to him with the quest open enchants the blade.
- **Fires and Fears of Old:** use the Ruining Fork near Iyyokuk the Lucid (west Dread Wastes, about 207, 4408); it counts the
  fork and his escape (no escape fight).
- **The Fabulous Miss Fanny (Valley of the Four Winds):** talk to Miss Fanny (she now has a talk option) = all three foods launched.
- **A Visit with Lorewalker Cho (Jade Forest):** talk to Cho at his house = the three chores done.
- **The Mariner's Revenge (Soggy's Gamble):** no harpoon boat: Jiao, the sea serpent west of the dock, is now hostile; kill it
  for all the hits. Is it reachable and fair to fight in the water?

## BO. New 2026-12-09 evening - quest pass 5 (after the 19:52 rebuild)
- **30052 Weed War** (Valley of the Four Winds, Gai Lan's field): 14 Ugly / Nasty Weeds now grow there. With the quest, right-click
  one: it should count "Weeds pulled", vanish, and grow back after 15 s. Check the weeds sit on the ground and the click works.
- **29930 What's Mined Is Yours** (Jade Forest): no cart ride. Walking back to Emperor's Omen completes it.
- **29744 Some "Pupil of Nature"**: entering the Woods of the Lost ticks it.
- **31277 Surprise Attack!** (Townlong): walk up to Ban Bearheart outside Niuzao Temple. There's no battle; hand in at the garrison.
- **30282 Burning Away the Filth** (Kun-Lai): every Shado-Pan Torch use counts one banner. Tell me if the torch won't cast.

## BN. New 2026-12-09 evening - quest pass 4: simplified scripted quests (after the 16:31 rebuild)
These quests needed retail scripts we don't have. Each now has a simpler route. Tell me if one feels too cheap.
- **30921 The Motives of the Mantid / 30925 Niuzao's Price** (Townlong, Tai Ho / Ogo): kill mantid in Kri'vess / the Sra'thik
  Incursion. Each kill has a 35% chance per clue or statuette piece, so about 6-8 kills. Tai Ho does not follow you.
- **30240 / 30242 Survival Ring** (Kun-Lai, Yumi Goldenpaw): step into the ring of posts east of Yumi. That completes it (no
  flames or blades).
- **31022 Kypari Zar** (Dread Wastes): click the Sonar Tower. Both objectives complete (no Korven defense event).
- **31186 Dog Food** (Dread Wastes): kill Rockshell Snapclaws. 14 new ones are spawned under water: check they sit on the seabed.
- **29967 Boom Goes the Doonamite!**: kill Riverstride Jinyu. **29725 SI:7 Report**: talk to Sully.
  **30930 Pick a Yak**: lasso a Wild Townlong Yak. **30795 Staying Connected**: use the Tongue of Ba-Shon.

## BM. New 2026-12-09 afternoon - quest pass 3 (after the 15:06 rebuild)
- **The Challenger's Ring** (Townlong Steppes, Shado-Pan Garrison, quests from Master Snowdrift, level 90): talk to Chao the
  Voice / Lao-Chin / Hawkmaster Nurong / Tenwu standing in the garrison -> "I challenge you!" -> they attack; at 15% health they
  yield and the quest completes. Check: the option shows only with the quest, the fight is fair, they reset afterwards.
- **Forge Ahead!** (Isle of Thunder daily): Scout Captain Elsia (Alliance) / Daelin (Horde) now offer it.
- Of the 181 quests nobody offers: Wowhead says 150 are cut / obsolete. The other 29 start from events / items / level-ups and
  are listed in `docs/QUEST-BACKLOG.md`.

## BL. New 2026-12-09 afternoon - quest pass 2 (after the 13:39 rebuild)
- **33161 A Timeless Tour** (Timeless Isle): each of the 6 places ticks when you arrive (Old Pi'jiu, Red Stone Run, Croaking
  Hollow, Cavern of Lost Spirits, The Misty Strand, Firewalker Ruins).
- **30187 Flight Training / 30152 The Sky Race** (Jade Forest, Instructor Windblade): fly past each Race Flag (within ~30 yd) =
  one checkpoint, each flag once. Several flags sit on the sea surface (our data says z 0; retail balloons float higher) - tell me
  if they look wrong. The Finish Line (new, at The Arboretum, `.go xyz 1473.9 -2640.2 231 870`) counts after the 10 flags.
- **30051 The Great Water Hunt** (Gilded Fan): walk up to a Swirling Pool -> 3 Gladewater (Mudmug doesn't need to follow).
- **30929 Bad Yak** (Townlong Steppes): talk to Ruthers -> 4 options (pet / apple / nudge / mount), each ticks one line.
- **31319 Emergency Response** (Jade Forest): use Cho's Fireworks next to Admiral Taylor (new spawn - check he stands on the
  ground, not inside wreckage), Mishka and Sully.
- **32684 / 32685 Ben of the Booming Voice** (Valley of the Four Winds, `.go xyz -625.9 559.7 149 870`): new spawn, gives / takes
  the two fishing quests. Check z.
- New GM helper for spawns: `.arpg test height <map> <x> <y>` prints the ground z.

## BK. New 2026-12-09 - Sunsong Ranch farm (q5-sunsong-farm; after the next rebuild)
Each character has their own plots at Sunsong Ranch (Valley of the Four Winds), seen only by them. A crop grows in 10 min,
then it is Ripe / Plump / Bursting / Runty or has a problem to fix first. Teleport: `.go xyz -161.5 634 165.5 870` (or fly there).
- **Learn and Grow tutorial** (from Farmer Yoon, 30254-30256): 2 plots appear. Right-click the soil to till (ticks
  "Soil Tilled"), use the EZ-Gro seeds on it (ticks "Seeds Planted"), ~15 s later it is Parched: water it with the watering
  can (right-click), then right-click to harvest -> EZ-Gro Green Cabbage. Check each step ticks.
- **After 30257** the farm gives 4 plots. Buy seeds (e.g. Green Cabbage) from Merchant Greenfield, plant, come back after 10 min.
  Problems: Parched = watering can, Infested = bug sprayer, Wiggling / Alluring / Occupied = a pest jumps out (kill it),
  Smothered / Wild / Tangled = right-click to pull. Harvest gives produce (5, plump 8, bursting 2x8).
- Is each plot at the right place and height (not floating / sunk)? Do the plants look right?
- Leave and come back / log out and in: plots keep their state.
- GM shortcuts: `.arpg farm Nordon status`, `.arpg farm Nordon unlock 16` (more plots, until relog), `.arpg farm Nordon grow <plot>`.
- **Question:** which Tillers rank opens plots 5-16? Now Friendly / Honored / Revered (+4 each) - tell me if you remember it differently.
- A Second Hand (hire a farm hand) is not in yet: it needs the Tillers Best Friend system (in the backlog).

## BJ. New 2026-12-09 day - quest pass 1 (fix-quests skill; after the 09:37 rebuild)
Hard / parked quests now live in `docs/QUEST-BACKLOG.md` (what's missing + next step for each). Broken 85 -> 75.
- **30927 Give Them Peace** (Townlong Steppes): right-click a fallen Fear-Stricken Sentinel -> it counts and the body vanishes
  (back in 5 min). Check: the click works on the "dead-looking" body at all.
- **29733 SI:7 Report: Lost in the Woods** (Jade Forest): talking to Rell Nightwind ticks "Listen to Rell's report".
- **31077 Evie Stormstout** (Dread Wastes, Sunset Brewgarden): talking to Chen Stormstout ticks both objectives (no eulogy scene).
- **29951 Muddy Water** (Valley of the Four Winds): using a Muddy Water pool gives the Stoppered Vial.
- **29900 An Ancient Legend** (Jade Forest, Den of Sorrow): the Shade of Ling Heartfist drops the Song of the Vale.
- **29753 Back to Nature** (Jade Forest, Tideview Thicket): killing Raging Beast Spirits counts (8).
- **30695 Ahead on the Way** (Krasarang, Temple of the Red Crane): killing the Maw of Despair in each pagoda cleanses it.
- **31509 Fear Takes Root** and **32226/32528 Into the Crypts** should already have worked (the audit was wrong). Tell me if not.
- 8 more quests turned out to be cut by Blizzard (Wowhead: "no longer available"): listed in the backlog, ignored.
- Question: Ben of the Booming Voice (fishing quests 32684/32685) is missing. If you're ever near his Wowhead spot in the
  Valley (Halfhill area), a `.gps` where he should stand lets me place him exactly.

## BI. New 2026-12-09 overnight - Pandaria quests that were stuck (q4, after the next rebuild)
Full list of what is still broken: `docs/PANDARIA-QUEST-AUDIT.md` (99 quests you can pick up but not finish, by zone).
- **29932 The Temple of the Jade Serpent** (Jade Forest): talking to Elder Sage Wind-Yi at the temple now ticks "Wind-Yi spoken to".
- **30797 It Was Almost Alive** (Kun-Lai, Tomb of Conquerors antechamber, next to the Torn Page): the open book "Curious Text" now
  offers the quest, so Lorewalker Cho's Thunder King chain can start (30800 later still needs its tablet fragment - not fixed yet).
- **31004 Preserved in Amber** (Dread Wastes): the Klaxxi Tuning Fork on the Ancient Amber Chunk completes the quest.
- **30156 Feeding Time** (Jade Forest): Saltback Meat thrown to a hatchling counts.
- **32305 / 32637 Overpowered** (Isle of Thunder): the Mana Crystal on a Mana Focus / Collector counts.
- **New givers / hand-ins** (from TrinityCore's retail data + Wowhead map pins, file 2026_12_09_02): Rell Nightwind (29733, Jade
  Forest), Anduin (30268 The Murksweats, Krasarang), Sully (30565), Scout Captains Elsia / Daelin (32292 / 32587 Forge Ahead!, Isle of
  Thunder), the Sunsong Ranch **Work Orders** board + **Empty Crate** (16 farm work orders), 30 Pheromone Mines (31504 Ordnance
  Disposal, Dread Wastes), and 186 missing quest-giver / hand-in links (e.g. Cho takes 31011 Enemies At Our Door; Celestial and Isle
  of Thunder dailies now offered). Check that new NPCs / objects stand on the ground (z is copied from the nearest thing nearby).
- **Question:** the Sunsong Ranch farm (Tillers: plant / harvest seeds on your plots) is not in the server at all - about 25 of the
  85 still-broken Pandaria quests are farm quests (Work Orders, votes, "The Cabbage Test"...). Build it as its own change
  (q5-sunsong-farm, a few evenings)? Answer here.
- Still broken, needs research: the Shado-Pan Challenger's Ring dailies (31127, 31128, 31220, 31221) - each challenger has ~12
  look-alike NPCs at the garrison and none is scripted; the Thunder King tablet fragment for 30800.
- Note: you chose the TrinityCore world DB. It turned out to have almost no Pandaria spawns (552 creatures on the whole continent),
  so spawn positions come from Wowhead map pins; TrinityCore gave the quest giver / hand-in links.

## AS. New 2026-12-03 - vehicle quests that never gave you the vehicle (after the next world restart)
1. **26082 To Battlescar!** (Stonetalon, General Grebo): accept it -> you sit in a Krom'gar Demolisher and drive it (1 = Hurl Boulder, aim on the
   ground; 2 = Ram). Glaive Throwers and Alliance soldiers count. Step out -> it vanishes; Grebo's "I need a Krom'gar Demolisher" gives another.
2. **26649 Drive-By Piracy** (Cape of Stranglethorn, after Ol' Blasty): the Bloodsail Oarsman outside the Crimson Veil -> "I need a boat with a
   cannon" -> you steer the boat; "Fire!" on the Venture Co. Oil Workers on the shore counts.
3. **26697 The Final Voyage of the Brashtide**: Kebok (Booty Bay flight master) -> "I need a wind rider and a sack of handbombs" -> you fly the
   wind rider (space = up); the Brashtide boats are out at sea north-west of Booty Bay; each crewman or boat a handbomb hits dies and counts.
   Tell me if the wind rider can't climb or the bombs hit nothing.

4. **26074 Beginning of the End** (Overlord Krom'gar): "Send me to the Sludgewerks in the balloon" -> counts, then a flight to the Sludgewerks.
   **26077 Final Delivery** (Jibbly Rakit): same, flight to Cliffwalker Post.
5. Alliance / high level (only if you play there): 24939 Shore Battery (Southern Barrens) and 26708 Siege Tank (Redridge) can be mounted and
   shoot; TCPP click data ported for Northrend / Hyjal / Deepholm / Twilight Highlands mounts and turrets (list in openspec q3 proposal).

## AI. New 2026-12-02 - Stonetalon wagon quest hand-in (live now, no restart)
1. On Morda, go to Saurboz at the Fold. The "?" over him should be yellow (if grey: `/reload` or walk away and back).
2. Hand in "We're Here to Do One Thing, Maybe Two..." - the next quest (25999) should be offered.
3. Report: works yes/no; any other quest that only completes after a ride you skipped.

## O. New 2026-11-29 16:55 - quest rides (live, no restart)
1. **Crisis at Splintertree:** talking to Gorka now also takes you to Kadrak at Mor'shan Ramparts.
2. Same fix on Crossroads Caravan Pickup, Raging River Ride, SI:7 Drop, Kor'kron Drop, Up to the Citadel (if you get there).
   "To the Summit" / "To New Thalanaar" already fly you (real flight paths).
> Result:
