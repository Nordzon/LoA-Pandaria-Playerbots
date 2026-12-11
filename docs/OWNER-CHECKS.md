# Owner checks (in game) - character: Lokond

Work top-down; write the result under each section (`> Result: ...`; "ok" or "no: what happened" is enough). Always start
the client as **`Wow-64-all.exe`** (stock `Wow-64.exe` ignores our patch: plain blues, no new race-class pairs). Commands go in
the chat box exactly as written.

**Confirmed and removed:** 2026-12-04: Gunslinger on Nordok (AY: axe shots, 8 yd "Out of range", normal range with a bow), Vow buffs go when you change Vows; Moyrok set up (AZ). Battle Caster on Lorida (AW, "works great"). 2026-12-03: no more "?" items (AU, login push: "All back! Good stuff"). 2026-12-02: yellow quest arrow (AK, "simply great"), launcher teleport (AL). charms + Charm Pouch (B1, "working really well"), companion + dialogue, salvage/catalysts, Champion/Unique tags and drops, Paragon, professions panel,
any weapon, character creation, catalysts, potion effects, mount purchase, client patch retest (0b), loot beam + Champion
glow (2), mount vendor window (4), potion tooltip (5), blank bases use (7). 2026-12-01 confirmed and removed: smaller shrines (Y "perfect size"), ground mechanics (X "loving it"), prices x3 + drop tables (W "may tune later"), potions v2 / account professions (U), shield + filter presets (T), no soulbound (S), low-level gear (R), "of Speed" (Q), ArpgUI alerts (P), quest loot (N), friendly Superuniques / goblins (M), Superunique squares (L), no level-up glow (K), loot filter rules (I), auction lines + respec (G), companion professions (F), gathering map (E), Champion camps (D), 999 stacks / trainer (C), shrines / goblins / rifts (B), any-weapon abilities (A), add-on files (1), Superuniques everywhere (2), companion windows (3), multi-player rules (6).

## 0. Handy commands
| What | Command |
| --- | --- |
| Set level (1-90) | `.character level Lokond 20` |
| Gold (6000 g) | target yourself, then `.modify money 60000000` |
| Teleport | `.tele goldshire`, `.tele stormwind`, `.tele ValeofEternalBlossoms` |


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

## BV. New 2026-12-11 - Crushing Blow tooltip (item locks closed)
1. Hover an item with "of Crushing": "Crushing Blow damage N%: hits for X% of the target's current health (elites Y%)";
   the Imbue window shows the same. Old items have their roll too (all 5 lines in the DB rolled at the 00:50 startup).

## BT. New 2026-12-10 - exotic gems / enchants, new proc scale, Superuniques drop 3 (m24 + m24b)
The client patch is already rebuilt and installed (new proc texts, gem texts, GemProperties); start `Wow-64-all.exe` fresh.
1. **Superunique drops:** kill an overland Superunique: **3 items** drop (at most one Unique).
2. **Proc scale:** an old item with "x% chance on hit to cast Fire Nova" now shows 20-80% (it was moved to the new scale at
   startup). Procs feel like 1 per second at most (global cooldown). Hover the item: a blue line "Proc damage N% of power" shows
   its rolled damage (needs ArpgUI; it may appear a moment after the tooltip opens).
3. **Gem:** set Jewelcrafting high (`.setskill 755 600`), get 40 bars of the bracket (e.g. `.additem 72096 40` for level 90) and
   about 23 g. Companion > Professions > Jewelcrafting > Workbench > **Exotics**: pick a proc, Craft. Socket the gem into any
   socket (prismatic). A second gem of the same proc on your gear is refused ("Unique-Equipped").
4. **Enchant:** Enchanting 600 (`.setskill 333 600`), 40 dust of the bracket (`.additem 74249 40` at 90). Workbench > Exotics: pick
   a proc and the worn item with the arrows (weapon: hit/spell/DoT procs; off-hand or shield: when struck; gloves or bracers:
   heal procs), Craft. The item shows "Exotic: ..." and the proc works. Enchant the same item again with another proc: the
   new one replaces the old one (only one exotic enchant per item).
5. **Feel:** are the procs too strong / too weak at 90 (rank 6: 70-80% chance, 150% of your higher of AP and SP)?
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

## BH. New 2026-12-09 - % spell power / % weapon damage on the sheet, Siphon tooltip (after the next rebuild + add-on install)
- Equip the Energetic Rod "of the Magus" (+6% spell power): Spell Power on the character sheet goes up ~6%; DoTs hit harder too.
- A "Cruel" weapon (+15% weapon damage): the weapon damage on the sheet goes up 15% (white hits and weapon abilities).
- Demonic Siphon (in Dark Apotheosis, hover the button that was Drain Life): the tooltip shows the real numbers.

## BG. New 2026-12-08 - flight paths catch up (m22, after the next rebuild)
- Log in: a chat line "[ARPG] N more flight paths in lower-level zones learned" (once; your known paths catch up).
- Talk to a flight master in a new zone: you also get every flight path of your faction on that continent in zones that start
  at a lower level. Open the flight map and check the lower zones are lit; higher zones stay unknown.

## BF. New 2026-12-08 - solo Dungeon Finder, warlock Tank, Siphon numbers, quest respawns (after this rebuild; start WoW fresh)
- Dungeon Finder (I): new **"Solo"** box left of Find Group (was above it, covering the list: moved, next add-on install): tick
  it, pick a dungeon (or Random), Find Group -> the "dungeon ready" popup comes at once -> Enter -> you are in, alone. Only when you
  are not grouped. **Owner 2026-12-08: works, got in.**
- Warlock **Tank** box: first try un-ticked itself (the client drops Tank for warlocks). Next build: the add-on keeps the tick and the
  server joins you as Tank (`.lfgtank`). Check: tick Tank, it stays ticked, the dungeon-ready popup shows the tank icon.
- Leave via the eye icon "Leave Dungeon" / teleport out: you land back where you joined and the dungeon closes.
- Demonic Siphon tooltip: real numbers ("X Shadow damage at once and Y more over N sec"), changing with level and spell power.
- Quest mobs and quest objects (e.g. Bad Corn, the gourd quest) come back after 20 s. **Owner: works** (corn/apples = on the ground).
- Bad Corn / Rotten Apple **sparkle** while you still need their monster; stop sparkling once that count is full.

## BE. New 2026-12-06 - Bodyguard Vow (43)
Swear **Bodyguard** at the companion's Vows page (any class, slot 1 from level 20).
- A Voidwalker-looking Bodyguard appears beside you, at your level; your maximum health drops by 25% (buff tooltip).
- Pull a few mobs (neutral ones too): it taunts what attacks you or your group (Suffering), hits back with Torment (energy
  bar), and as a healer you can heal it. If it dies it stays dead: cast **Summon Bodyguard** (taught by the Vow, 8 s cast,
  30% of your resource; moving cancels it). Give up the Vow: it goes.
- Warlock tank (Nordrak): **Demonic Siphon** now costs 60 Fury, hits for 20% at once and drains the rest over 18 s (debuff
  'Demonic Siphon' on the enemy, up to 5 stacks); the ticks heal you. New tooltip.
- Potions: a ladder now - Minor 20%, Lesser 22, plain 25, Greater 28, Superior 30, Major 32, Super 35, Runic 36, Mythical 38,
  Master 40% (healing and mana alike); tooltips say so.
- Demonic Siphon's debuff shows its stack number (1-5).
- Professions panel (T button / `/prof`): a section per profession with its window and extras (Milling, Disenchant,
  Prospecting, Smelting, Basic Campfire).
- Quest items: with 9 of 10 skulls, loot two corpses of a big pull - you get the 10th, the other skull stays on its corpse
  ("You can't carry any more of those items"). The loot companion leaves it too.
- Tuning (live, no restart): `.arpg config set Arpg.Vow.BodyguardHealthPct 100` / `BodyguardDamagePct` / `BodyguardTauntCdMs` ...
> Result:

## BD. New 2026-12-04 - Lob pools, softer ground skills, warlock tank (m19 / m19b / m20)
Needs the client patch + add-on (close WoW once, I install them); without it the pools still work but the missile is
invisible and the Demonic Hide buff shows a blank name.
1. A Superunique now throws a **Lob** every 5-10 s (no cast bar, can't be kicked): a missile flies 2.5 s and lands where you
   stood; a 16 yd pool lies 10 s. The add-on shows "INCOMING: <colour> pool" with a countdown, then "LEAVE THE POOL!" while
   you're in it. Inside: 10% of max health per second (resistances / magic reduction help) + the colour's effect: green
   nothing, red nothing, blue 50% slower, purple silenced, gold 50% less hit chance, storm cloud disarmed. Step out ->
   it all stops at once. Check: does it feel dodgeable as melee and as ranged? Too frequent?
2. Pick the looks: stand in an open spot and tell me; I throw each colour's candidates at you
   (`.arpg lob preview <you> <missile> <pool>`), you say keep / next.
3. Ground skills (small and big) are now reduced by your defensive cooldowns / passives (Shield Wall, Barkskin, Pain
   Suppression, Dark Apotheosis...): e.g. a 900 hit with two -20% effects -> 576.
4. Small ground skills cast 2.5 s (was 2 s): easier to walk out.
5. Warlock: Dark Apotheosis gives **Demonic Hide** (6% less chance to be crit, like the other tanks); it goes when you drop it.
7. Hearthstone: cooldown 1 minute (m21; the button shows it too).
6. Potions: the tooltip no longer has the contradicting "ARPG: heals 10%" line (the green "Use:" 25% is right).
> Result:

## BC. New 2026-12-04 - tougher early game (m18, after the next rebuild)
1. Overland monsters around you are now your level +2 down to -1 (before +1 to -4) and have 10% more health and damage:
   fights at level 20 (Kardo / Lorida / Nordok in Ashenvale) take a bit longer and hurt a bit more.
2. A Superunique now drops four ground skills in a cycle: a **small** one 3-5 s into the fight (2 s cast, 50% of your max
   health, can always be interrupted - kick / stun / step out), then 3-5 s later a **big** one (as before), then the other
   small one, then the other big one, and so on. The small ones use different shapes from the big ones.
3. Crowd control on a Superunique is short: the first stun lasts 30% of normal, a second right after 10%, then almost nothing;
   10 s without crowd control and it resets. Kicks still stop the cast.
4. Fewer early blues: a quest reward blank below level 60 rolls a normal number of affixes (not always the most); a quest chain
   end gives a green below level 20 (blue from 20); Superuniques / Champions drop fewer blues at low level.
> Result:

## BB. Vows - everything still to test (2026-12-04 10:07). Start WoW fresh with `Wow-64-all.exe` (new add-on file + client patch).
Open the Vow window with companion > **Vows (powers with a price)** or `/vows`. Click a Vow, **Swear in slot 1**; **Give up** on the
slot. Switching is free and instant out of combat. Write `> Result:` under each block (ok / what went wrong).

**1. The window (any character, e.g. Kardo)**
1. Companion > Vows: the companion's menu closes and the Vow window opens; slot 1 shows "empty", slot 2 "opens at level 80".
2. Tabs General / Healer / Damage over time / Mana / Mechanics each list their Vows with icon, boon (white) and price (red);
   the mouse wheel scrolls when a tab has more than 7.
3. On Kardo the **Mana** tab is greyed with "needs a spec that uses mana", and Swear stays disabled for those.
4. Swear one: the slot shows it, its buff appears (name, icon, tooltip with boon + price). Give up: the buff goes.
> Result:

**2. Kardo - Orc rogue, level 20, Splintertree Post (Ashenvale), on your account.** Mailbox (companion > Mailbox): Blackfang +
Doomspike (daggers), 7 agility leather pieces, 50 gold; Lorida's Horde flight paths. Equip Blackfang in the main hand.
1. **Flanker** - without it: face a monster that faces you, Backstab -> "You must be behind your target". Swear Flanker: Backstab
   from the front works (Ambush from stealth too). Price: 10% less damage.
2. **Overdrive** - energy refills about 30% faster (watch the bar after spending it all); you take 15% more damage.
3. **Ravenous** - every kill gives back ~8% health and 15 energy (watch both bars on the killing blow).
4. **Chain Reaction** - pull 2-3 monsters, kill one with a big hit: the nearest other one takes the overkill + 20% (combat log).
5. **Restless** - use Evasion / Sprint, then kill monsters: each kill takes 3 s off their cooldowns.
6. **Opening Salvo** - your first 5 seconds on a fresh monster hit harder (+40%), later hits on it are 10% weaker.
7. **Charger** - Charge appears in the spellbook; use it on a monster 8-25 yards away. Give up the Vow: Charge is gone.
8. **Purifier** - get poisoned / cursed (spiders, casters): it comes off within about 8 seconds.
> Result:

**3. Lorida - Troll priest, level 20, Splintertree Post**
1. **Spellstride** - cast Smite / Flash Heal while running: the cast finishes (normally it stops).
2. **Mana tab** works for her: **Ascetic** (watch the mana bar: spells cost 30% less), **Meditation** (mana refills faster),
   **Blood Magic** (each cast takes half the mana and some health). **Overdrive** is greyed for her ("not for specs that use mana").
3. **Zealot** solo: no healing on yourself any more from your damage.
4. **Pyre** in a pack: crits explode on monsters around the target (crits are a bit smaller than before).
5. **Spellward**: caster monsters' spells hurt about 15% less; your max health is 10% lower.
> Result:

**4. Nordok - Orc hunter** (Gunslinger already confirmed)
1. **Soulbond** with your pet tanking: the pet loses health much slower; your own health drops a bit when the pet is hit.
2. **Packleader**: the pet hits 50% harder; you hit 25% less.
> Result:

**5. Moyrok - Worgen DK, level 20, Darkshire**
1. **Overdrive**: runic power fills faster, runes come back faster.
2. **Echo** or **Fester**: runic power spenders (Death Coil) cost 25% / 20% more (runes unchanged).
3. **Spellward**: magic hits (casters) hurt less.
> Result:

**6. Older Vow points nobody has tried yet (any character)**
1. Log out and in: the Vow and its buff are back. Die and resurrect: the buff comes back within 2 seconds.
2. With slot 1 empty, the companion reminds you in a chat bubble about once a minute (out of combat).
3. **Tumbler**: you get Roll (a short roll, then a speed burst). **Warden**: you get Shackle (Hammer of Justice, 3 s stun).
4. **Reaver** / **Arcing** in a pack: splash / jump damage in the combat log. **Glass Cannon** / **Juggernaut**: character sheet changes.
5. Bots have Vows: inspect a bot's buffs (tanks Juggernaut, others Glass Cannon / Reaver / Executioner / Volley / Arcing / Echo).
> Result:

## AT. New 2026-12-03 - forges, anvils and fires on the fly (after the next rebuild)
1. Out in the wild, companion > Professions > **Workstations** > Forge: a forge appears a few yards in front of you; smelt copper there.
2. **Set up all of mine**: every station your professions use stands in a fan (Anvil, Cooking Fire, Alchemy Lab...). Craft a
   Blacksmithing / Cooking recipe at them.
3. Walk away / stop crafting: about 5 minutes after your last craft at it, a station packs up (crafting keeps it there).
4. Companion > Professions > **Profession tools (N missing)**: hands you the hammer / kit / rod / inking set etc. you lack.
   Tell me if a station looks wrong (model) or sits inside you - the distance is `Arpg.Stations.Distance`.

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

## AR. New 2026-12-03 - Workbench brackets give their own level (after the next rebuild)
1. Leatherworking Workbench, Level 10 bracket: craft a green Leather Helm -> item level 15 (was 35). Level 20 -> item level 25.
2. Blacksmithing on Level 10: plate options say "not in this bracket" (plate is worn from 40).
3. After the first login: new items show normally (no question marks).

## AQ. New 2026-12-03 - damaging spells start auto-attack (after the next rebuild)
1. On Moyrok, pull a mob with Icy Touch from range and walk up without right-clicking: white hits start once you're in reach.
2. On a rogue/mage (if you have one): Sap / Polymorph a mob - no auto-attack starts and the mob stays asleep.

## AP. New 2026-12-03 - skinning never fails (after the next rebuild)
1. Skin corpses whose skinning requirement is close to your skill (the ones that used to fail with "try again").
2. Every attempt should succeed: no more "try again" in a row.

## AO. New 2026-12-03 - zone levels on the world map (client add-on: **restart the client**, /reload is not enough for new add-on files)
1. Open the map (M) and go up to Eastern Kingdoms. Every zone shows a coloured range at its centre (Elwynn 3-10, Westfall 10-18). Capitals show none.
2. Hover Westfall: the label reads "Westfall (10-18, up to 33)" ("up to" = the highest level its monsters scale to).
3. Open the Westfall map itself: "Level 10-18, up to 33" along the bottom.
4. `/arpgmap labels` hides the continent labels, again shows them. Clicking zones on the map still works.

## AN. New 2026-12-02 - loot companion and respawned mobs (after the next rebuild)
1. Farm one small spot long enough that the mobs respawn and you kill the same ones again.
2. Every corpse should be looted by the companion (before: corpses of respawned mobs were skipped).

## AM. New 2026-12-02 - Superunique queue box options (client add-on: restart the client or `/reload`)
1. `/arpgalert` opens "ArpgUI Alerts". New column on the right, "Queue box".
2. Untick "Lock the position": the box's title line shows even with an empty queue. Drag that line somewhere, tick the lock again.
3. Size slider (50-200%): text and box grow together. Lines slider (1-20): how many monsters show at once.
4. "Newest at the top": the latest find goes to the top row (unticked = next to the title line, as before).
5. `/reload`: everything should stay as you set it. `/arpgalert reset` puts the box back at the bottom right.

## AJ. New 2026-12-02 - cutscenes, floating gnomes, Superunique spots (after the next restart)
1. Stonetalon "Seek and Destroy": no Gnome Wing Commanders standing "out of range" on the ground any more (the bombers keep
   their own pilots, up in the air).
2. Superuniques spawn on the ground, never at a spot you can't reach.
3. Cutscenes: after any cutscene (skip one too), attack something at once. If auto-attack/range is broken again, run
   `arpg\scripts\gm.ps1 ".arpg test unitstate <name>"` - `on_cinematic=1` or `viewpoint=` not `self` is the stuck camera;
   `... unitstate <name> fix` now ends it without a relog.

## AI. New 2026-12-02 - Stonetalon wagon quest hand-in (live now, no restart)
1. On Morda, go to Saurboz at the Fold. The "?" over him should be yellow (if grey: `/reload` or walk away and back).
2. Hand in "We're Here to Do One Thing, Maybe Two..." - the next quest (25999) should be offered.
3. Report: works yes/no; any other quest that only completes after a ride you skipped.

## AH. New 2026-12-01 - loot companion picks up your demon's kills (after the 17:4x restart)
1. On the Warlock, let the demon land the killing blow on several mobs (and a few of your own).
2. The companion should visit every corpse, nearest first, once each; quest items stay for you to click.
3. Report: any corpse still skipped (roughly how: far away, mid-pull, after zoning?).

## AG. New 2026-12-01 - no holiday eggs in GatherMate2 (addon only, no server restart)
1. In game type `/reload` (or log in again). Chat should say "ArpgGatherData: imported 44813 nodes ...".
2. Kharanos minimap: the pink "Brightly Colored Egg" pile is gone; ore and herb nodes are still there.
3. Report: eggs gone yes/no, any other node type missing.

## AF. New 2026-12-01 - loot companion steps off the corpse (live since 16:28)
1. Kill a few mobs with quest drops: after the companion loots the last corpse it walks back next to you (about 2 yards,
   behind-left), so the quest loot on the corpse is clickable. `.arpg lootpet info <name>` shows dist=.
> Result:

## AE. New 2026-12-01 - Pandaren Death Knight start (after the restart)
1. Create a Pandaren Death Knight: on the Wandering Isle "Much to Learn" is in your quest log right away (talk to Master
   Shang Xi), no weapon in hand; "The Lesson of the Iron Bough" sends you to the weapon racks (the Warrior's racks: phase
   592 now also for Death Knights, fixed live 15:55 - leave the training area and come back, or relog) for a Trainee's
   Sword, then the normal Pandaren questline. No Frost Presence until 8 (AD).
> Result:

## AD. New 2026-12-01 - fewer chain blues, DK armour type, no early Frost Presence (after the restart)
1. Chain blues only at the end of chains of 5+ quests, and a quest counts for one chain only: Coldridge Valley now pays
   out once, on "Pack Your Bags" (was three times). All zones: 399 chain ends instead of 1,211.
2. A Death Knight under 40 gets mail chain/blank rewards (plate from 40), so rewards spread over the gear slots instead of
   falling back to the dagger you hold.
3. Moyrok: log in -> Frost Presence (aura and spell) is gone until level 8, Blood Presence at 10, Unholy at 40.
   `.arpg dk info Moyrok` shows presence_aura=none.
> Result:

## AC. New 2026-12-01 - Death Knights from level 1 (after the restart, the client patch reinstall AND a full client restart)
1. Create a Death Knight: no level-55 character needed. Horde race -> Deathknell, Alliance race -> Coldridge Valley,
   Pandaren -> Wandering Isle; level 1, the race's Warrior starter gear (also in the creation preview).
2. Spellbook: Plague Strike + Death Coil at 1, Icy Touch 3, Death Grip 5 ... specialization at 10, Death Gate 20 (all
   levels in openspec/changes/archive/...m15.../design.md). Talent window: tiers at 15/30/45.
3. Undead start: after "Scourge on our Perimeter" you get "Novice Elreth" straight away (no class scroll / trainer step).
4. Plate from 40 (mail before).
5. Damage at level 1 like other classes: Death Coil ~20-40, Icy Touch ~10-20, Plague Strike low double digits (spells scale
   with your level and attack power; at 90 Death Coil's base is ~1,130). Anything far above other level-1 classes: say which.
> Result:

## AB. New 2026-12-01 - next-tier materials from gathering (after the restart)
1. At level 25 in Hillsbrad: a copper vein also gives 1-4 Tin Ore; skinning a light-leather beast also gives 1-4 Medium
   Leather; Peacebloom / Silverleaf / Earthroot also give Mageroyal (from 15). Only one tier up (tin, not iron).
2. The level where each next tier starts is a column in `arpg_gather_next_tier` (e.g. tin 20, iron 30, mithril 40).
> Result:

## AA. New 2026-12-01 - Workbench brackets (after the restart AND a full client restart: Workbench.lua changed)
1. Open a Workbench: top left `< Level 20 >` switches the bracket (10 to 90). The line under the title says the skill-up
   colour (orange = sure, yellow, green = sometimes, grey = none) for your skill in that bracket.
2. Craft in a lower bracket than yours: your profession skill goes up (orange/yellow/green), and the item disenchants.
3. A blue now shows 3 catalysts and the essences (10 at level 20, 45 at 90); an epic 5 Grand Catalysts + essences.
4. A higher bracket than your level works too (the item needs that level to wear).
> Result:

## Z. New 2026-12-01 - quest chain rewards (after the restart)
1. Finish the last quest of a quest chain (5+ quests, see AD) in any zone: besides its normal reward a **blue** item lands in your
   bags ("Chain complete! Your reward: [...]"), at your level but no higher than the zone's top level. The quest text says
   "Chain reward: a Blue item at your level." at the bottom. (Quest text the client already cached may need a new session.)
2. In Cataclysm / Pandaria zones the zone's main story chain (one per faction) ends with an **epic** instead.
3. Check one: `.arpg questchain info <questId>` tells whether a quest is a chain end and what it gives.
> Result:

## V. New 2026-11-30 18:00 - Workbench, Imbue, catalysts by choice (after the restart AND a full client restart: new add-on file)
1. **Catalysts:** normal recipes no longer eat a catalyst from your bags (they are spent only in the Workbench and Imbue).
2. **Workbench:** companion > Professions > Blacksmithing (or Leatherworking, Tailoring, Jewelcrafting, Engineering,
   Inscription, Enchanting) > Workbench. A window like the base crafting one: pick a slot / type on the left, Green / Blue /
   Epic on the right, see the reagents (have / need), the catalyst and the gold, press Craft. You get a blank at your
   10-level bracket with the most affixes for its quality. Epics from level 60. `/workbench 164` opens it by hand.
3. **Imbue (Enchanting):** companion > Professions > Enchanting > Imbue. Left: affixed items in your bags (not equipped, not
   Uniques). Click an item, click a line: **Reroll line** (Enchanting 150, 5 essences + Lesser Catalyst), **Raise tier**
   (300, Greater Catalyst, up to your level's top tier). Pick an affix in the lower list: **Add affix** (450, Grand
   Catalyst, needs a free line). The other lines keep their values. `/imbue` opens it by hand.
> Result:

## O. New 2026-11-29 16:55 - quest rides (live, no restart)
1. **Crisis at Splintertree:** talking to Gorka now also takes you to Kadrak at Mor'shan Ramparts.
2. Same fix on Crossroads Caravan Pickup, Raging River Ride, SI:7 Drop, Kor'kron Drop, Up to the Citadel (if you get there).
   "To the Summit" / "To New Thalanaar" already fly you (real flight paths).
> Result:

## J. New 2026-11-28 23:40 - less profession grind (after the restart + client patch reinstall)
Start `Wow-64-all.exe` fresh after I reinstall the client patch (the client's own gathering requirement is lifted there).
1. **Catch-up gathering:** any herb or ore node above your skill can be gathered: you get the materials of the best node
   your skill allows (Mining 1 on Thorium = copper), plus the skill point. Same for skinning: a creature above your skill
   gives the leather of your bracket (Light, Medium, Heavy...): its corpse level drops to what your Skinning allows half a
   second after the kill (the client checks that itself). Fishing pools above your skill: no catch, still the point.
   An orange line tells you when it happened.
2. Gathering gives half the XP it used to (Rate.XP.Gather 3 -> 1.5).
3. Normal gathers, skinning and mob drops: trade goods (ore, stone, herbs, cloth, leather...) come 2-4x per stack.
3. Crafting: each skill-up gives 5 points (was 2), recipes stay yellow 25 points longer and turn grey 50 later - one
   recipe should carry you through several brackets.
4. Settings if it feels off: `Arpg.Gather.AnySkill`, `Arpg.Loot.MaterialMultMin` / `MaterialMultMax`,
   `Arpg.Craft.YellowExtend` / `GreyExtend` (arpg.conf), `SkillGain.Crafting` (worldserver.conf via write-confs).

> Result: 

## H. New 2026-11-28 20:00 - healer / caster power (make a healer and play)
Client patch rebuilt (new tooltip texts): start `Wow-64-all.exe` fresh.
1. Caster gear (anything with Intellect) can now roll: **of the Soul-Drinker** (spell life leech), **Steady** (less pushback +
   less damage per extra attacker), **of Warding Light** (healing yourself shields you), **Searing / Frozen / Crackling /
   Hallowed** (chance on heal to hit your target), **of the Inferno / Blizzard / Tempest / Dawn** (chance on heal to hit all
   enemies within 8 yd). Low-level items roll small values (T1), they grow with item level.
2. Quick try without farming: `.arpg test effect <char> heal_nova_holy 4500` (and `heal_shield_pct 2500`, `steady_pct 7000`,
   `spell_leech_pct 300`, `heal_proc_fire 3500`); remove with the same number negative.
3. Drops: about 2 of 3 gear drops fit your spec (main stat + armour type), 1 in 4 another spec of your class (e.g.
   Agility leather on a Mistweaver), the rest random. Heal procs have a short cooldown (0.5 s single, 1 s nova).
4. Feel: pulls with 3-4 monsters on a healer - survivable now? Procs too strong / too weak?
4. Also live: free spec/talent resets on the companion (section G), auction affix lines (G), Cooking/First Aid/Fishing
   learnable from the companion.

> Result:

## A2. New 2026-11-27 22:05 - starting quests for new race/class pairs (Nordana)
1. Nordana: go to Ilthalaine (or Melithar Staghelm): "Simple Sigil" is offered - take it, it's done at once.
2. Hand it in to Alyissia (the Warrior trainer in Aldrassil): "Learning New Techniques" - also done on accept; hand it in.
3. "Priestess of the Moon" follows, and the rest of Shadowglen as usual.
4. Any other new race/class character later (e.g. a Human Shaman in Northshire): Marshal McBride should offer "Beating Them
   Back!" at level 1.

> Result:

## 4. Questions for you (no testing)
1. ~~Bots' loot rolls~~ - answered "bots never Need is perfect" (already so via playerbots `LootNeedRollLevel` 1; now pinned).
2. ~~Unique bad-luck counter~~ - answered "one shared counter" (built; `Arpg.Superunique.SharedBadLuck` 1).
> Answers: 1. Bots never need is perfect. 2. One shared counter.

## 5. Friends: your part (when you want to invite mates; guide: `docs/FRIENDS.md`)
The sign-up page, the network settings and the client kit are built and tested. What only you can do (system changes):
1. Install Tailscale, note your 100.x address, share your PC with your mates.
2. As administrator: the firewall rule for 3724/8085/8090 from Tailscale, and **limit the existing "Port 3307" rule** (MySQL is
   reachable from your network today - see FRIENDS.md step 2).
3. Fill in `network.local.ps1` and `signup.local.json` (copy the .example files), then tell me: I'll do the one restart with you.

> Result:

## Later: auction house
`.tele stormwind`, Trade District auctioneer: mostly materials, some gear, about a third of the green-epic gear with affixes.

## Playtests (standing list - write notes whenever you've played; no rush)
Moved here from the change folders so finished features can be archived. Tuning goes into `docs/BALANCE.md`.
- World scaling: at 85 in Northshire, Westfall, Jade Forest - kill times feel right?
- Loot: an evening of levelling - are drops exciting?
- Champion packs: an at-level character beats a pack in 30-60 s?
- Paragon: 5 or more levels in a 2-hour session at the start?
- Dungeons: solo a 5-man as tank, DPS and healer.
- Companion: clear 3 packs in Jade Forest - it never gets stuck and feels fast enough.

> Notes:
