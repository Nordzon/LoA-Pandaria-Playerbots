# Owner checks (in game) - character: Lokond

Work top-down; write the result under each section (`> Result: ...`; "ok" or "no: what happened" is enough). Always start
the client as **`Wow-64-all.exe`** (stock `Wow-64.exe` ignores our patch: plain blues, no new race-class pairs). Commands go in
the chat box exactly as written.

**Confirmed and removed:** charms + Charm Pouch (B1, "working really well"), companion + dialogue, salvage/catalysts, Champion/Unique tags and drops, Paragon, professions panel,
any weapon, character creation, catalysts, potion effects, mount purchase, client patch retest (0b), loot beam + Champion
glow (2), mount vendor window (4), potion tooltip (5), blank bases use (7: "all of these" - built, see 1 below).

## 0. Handy commands
| What | Command |
| --- | --- |
| Set level (1-90) | `.character level Lokond 20` |
| Gold (6000 g) | target yourself, then `.modify money 60000000` |
| Teleport | `.tele goldshire`, `.tele stormwind`, `.tele ValeofEternalBlossoms` |

## Z. New 2026-12-01 - quest chain rewards (after the restart)
1. Finish the last quest of a quest chain (3+ quests) in any zone: besides its normal reward a **blue** item lands in your
   bags ("Chain complete! Your reward: [...]"), at your level but no higher than the zone's top level. The quest text says
   "Chain reward: a Blue item at your level." at the bottom. (Quest text the client already cached may need a new session.)
2. In Cataclysm / Pandaria zones the zone's main story chain (one per faction) ends with an **epic** instead.
3. Check one: `.arpg questchain info <questId>` tells whether a quest is a chain end and what it gives.
> Result:

## Y. New 2026-12-01 00:15 - smaller shrines (live)
1. Shrines are a quarter of their old size (no camera snap when you walk past). Still too big / too small? Say a number:
   `.arpg config set Arpg.Shrine.Scale 0.25` tries it live.
> Result:

## X. New 2026-11-30 - Superunique ground mechanics (after the restart AND a full client restart: new add-on file)
1. Fight a Superunique: 4-8 s in it casts (cast bar) one of its two ground mechanics, then every 10-15 s, at random
   the interruptible one ("INTERRUPT <name>!" + countdown) or the one with the shield on the cast bar ("MOVE!"). The cast
   is 5.0 s at level 10, 0.2 s faster every 10 levels (3.4 s at 90). Kick it -> the circles vanish at once.
   Tuning: `arpg_mechanic_shape.cast_ms` (base per shape), `Arpg.Mechanic.*` in arpg.conf.
2. Earthquake circles show the area; at 0 they explode. Inside: 90% of your current health. Interrupt (kick / stun /
   silence) the interruptible one and the circles vanish. Your companion takes half.
3. Skills: two "ordinary" skills per Superunique from a bigger pool; from level 60 a short stun (max 2 s).
4. `/arpgmech sound off` mutes the countdown; `/arpgmech test` shows the banner.
> Result:

## W. New 2026-11-30 18:40 - companion prices x3, Champion / Superunique drop tables (after the restart)
1. **Companion prices:** Buy catalysts 30 / 90 / 270 essences; Blank bases 15 / 45 / 135.
2. **Drops:** a Champion or Superunique kill gives ONE item: green / blue / Unique by your level (Superunique 90/9/1 at 1,
   80/15/5 at 50, 70/20/10 at 90; Champion 95/5/0, 90/9/1, 80/15/5; in between it slides). No bad-luck counter.
   One item per kill (confirmed by the owner 19:05).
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

## U. New 2026-11-30 14:56 - potions v2, account professions, pet loots in combat (after the restart)
1. **Potions:** Healing / Mana 25%, Rejuvenation 20% (shared 10 s cooldown). **Restorative Potion** = Regeneration: out of
   combat only, 100% health and mana over 15 s, stops if you enter combat, no cooldown. Drops from monsters.
2. **Account professions:** log in on another character of the account: it gets the professions, skill and recipes of
   the others (chat line "Professions shared from your other characters").
3. **Pet looting:** the companion loots during fights too.
4. **Companion > Professions > Trainer:** opens (fixed 16:46 - confirmed by the owner).
5. **Companion > Professions > <profession> > Supplies:** a vendor with the reagents base vendors sell (vials, thread, flux,
   dyes, spices ...), at the normal price.
> Result:

## T. New 2026-11-30 07:40 - shield stays on, loot filter presets
1. Paladin: fight Champions / Uniques that drop bows or staves - the shield stays equipped.
2. `/lootfilter`: "Add presets" adds 8 rules switched off (grey); tick one to use it, untick to stop. Reset = "sell greys" only.
> Result:

## S. New 2026-11-29 23:00 - no soulbound (after the restart AND the client patch reinstall)
1. Tooltips no longer say "Binds when picked up / equipped"; no "will bind it to you" prompts when looting or equipping.
2. Items that were already soulbound are tradeable / mailable / sellable on the AH after your next login.
> Result:

## R. New 2026-11-29 22:35 - low-level gear (after the restart)
1. Below level 10 drops should now include your armour type in every slot (blank bases from level 1), not mostly cloaks.
> Result:

## Q. New 2026-11-29 21:00 - "of Speed" works mounted and stacks (after the restart)
1. Boots with "of Speed" (or Long Road / Paragon move speed): you are faster on foot AND mounted (also swimming / flying), and
   it adds on top of sprint-type buffs. `.arpg loot effects Morda` shows `speed_mult=` and `run_rate=`.
> Result:

## P. New 2026-11-29 20:10 - ArpgUI alerts replace NPCScan (after the restart; add-on already copied into the client)
_NPCScan and ArpgNPCScan were moved to `Interface\AddOns_disabled` (move them back to undo).
1. Superuniques (orange), Treasure Goblins (gold), classic rares (blue) and Champions (green) within ~100 yd, every spawn.
2. **Options:** Esc > Interface > AddOns > "ArpgUI Alerts" (or `/arpgalert`): per type "Queue" and "Alert" (banner, sound,
   chat line, TomTom arrow), plus sound / TomTom. Default: all on, Champions queue only.
3. **Queue, bottom right:** rolling last 10. Click a row = target it. Its x = remove it and ignore that monster until you log
   out ("Forget dismissed monsters" undoes it). A monster that dies, despawns or is farther than the leave distance (350 yd)
   leaves the queue and comes back when you are within the alert distance (100 yd) again - both sliders in the options.
4. Old persistent TomTom arrows: `/way reset all`.
> Result:

## O. New 2026-11-29 16:55 - quest rides (live, no restart)
1. **Crisis at Splintertree:** talking to Gorka now also takes you to Kadrak at Mor'shan Ramparts.
2. Same fix on Crossroads Caravan Pickup, Raging River Ride, SI:7 Drop, Kor'kron Drop, Up to the Citadel (if you get there).
   "To the Summit" / "To New Thalanaar" already fly you (real flight paths).
> Result:

## N. New 2026-11-29 14:30 - quest loot at your level, wearable blues/epics (after the restart)
1. **Quest rewards:** take a gear reward: in the bags it becomes a "Blank base" of the same slot/type/quality at your level
   with a full set of our affixes (the quest window still shows the original).
2. **Epics/blues at low level:** gear drops should always be your armour type and wearable at your level (down-scaled
   epics/blues exist now for every bracket).
> Result:

## M. New 2026-11-29 13:20 - friendly Superuniques, Brutusk, Treasure Goblins in NPCScan (after the restart)
1. **Superuniques of your own side** (Apothecary Falthis, Ashenvale): now hostile and attackable.
2. **"Got Wood?" (13628):** clicking Brutusk gives the credit and teleports you to Gorka, Warsong Labor Camp (72.9, 80.4).
3. (NPCScan dropped 2026-11-29 - see P: ArpgUI alerts instead.)
4. **Auto-attack lost again?** Don't relog - tell me; I read `.arpg test unitstate Morda`, then `... fix`.
> Result:

## L. New 2026-11-29 01:10 - Superunique squares, levels +1..-4, less aggro (after the restart)
1. **Superuniques per square:** ride through a big zone (Ashenvale): roughly every 400 yards a "Unique" monster should be
   about (zone message "<name> stalks <area>!"). `.arpg superunique info Morda` shows `square live=1` where you stand.
2. **Levels:** ordinary monsters now range from 1 above you to 4 below.
3. **Aggro / pulls:** monsters notice you from about 60% of the old distance, and fewer neighbours join a fight.
> Result:

## K. New 2026-11-29 00:20 - no level-up glow / sound (client patch reinstalled, server change live)
1. Walk or ride into a zone with many monsters: their level changes are now done beyond your view (150 yd), and the
   level-up glow and "ding" are removed from the client entirely. Look for any monster flashing or dinging as you approach.
2. Champion packs / Superunique adds spawning in view: any flash there? (if yes, say so - next build sets their level before they appear).
3. Your own level-up: no glow and no sound now (as agreed). The level-up banner text still shows.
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

## I. New 2026-11-28 23:00 - loot filter: gear-only rules + rule builder
1. `/lootfilter` (or the L button): quick buttons are now **Sell grey gear** / **Sell white gear** - copper, stone and other
   materials are never sold by them.
2. **New rule...** (bottom right of the filter window, or `/lootrule`): a window with one button per condition (click to
   change, right-click back): quality from/to, item type (any / gear only / not gear), usable, affixes, best tier, vs
   equipped, then sell / leave / pick up / highlight. The preview shows the rule in words; **Add rule** saves it.
3. Typed rules can use `gear=1` (weapons/armour only) or `gear=0` (everything else).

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

## G. New 2026-11-28 19:30 - auction affix lines, free respec (after the next restart)
1. Auction house: hover a green/blue gear listing: under the tooltip our affix lines appear in white (e.g. Shadowfang
   "+1 Intellect, +1 Agility, +1 Stamina"). The client's own suffix line above them ("+6 Agility") is not on the item -
   ignore it (or tell me and I'll hide it). Only ~2% of listings carry affixes (most are materials).
2. Companion -> Class trainer -> "Reset my talents (free)" / "Reset my class specialization (free)": a confirm box, then the
   talent window (N) lets you pick again; no gold taken, as often as you like. Dual Specialization is free too.

> Result:

## F. New 2026-11-28 16:15 - companion Professions (trainers + recipes for gold) - live now
1. Right-click the companion -> **Professions**: all 14 (11 + Cooking, First Aid, Fishing); known ones show your skill,
   others "(not learned)" with **Learn Apprentice <name>** inside.
2. Pick one -> **"<Profession> trainer (all ranks and recipes)"**: a normal trainer window with every rank and recipe that
   any trainer of that profession teaches (stock prices). Learn something: it works like a real trainer.
3. Same menu -> **"Reputation recipes for gold"** (Jewelcrafting 3 pages, Leatherworking 2): recipes that normally need
   reputation, tokens or dailies; no reputation needed here. Buy one and use it: you learn it.
4. Prices (gold, by the recipe's required skill): up to 300: 25 / 375: 75 / 450: 150 / 525: 300 / 600: 600; epic x2.
   Too cheap or too dear? (Changed in a table, no rebuild.)
5. Morda: Leatherworking was a skill without its spell; it now shows here too (trainer -> Apprentice), or use
   Class trainer -> Learn a new profession.

> Result:

## E. New 2026-11-28 14:50 - gathering map (GatherMate2 + our own node database)
1. Install GatherMate2 1.27-2 (the last 5.4.8 build): https://www.wowace.com/projects/gathermate2/files/817391 - unzip into
   Interface\AddOns (folder GatherMate2). ArpgGatherData is already installed and needs it.
2. Log in: chat says "ArpgGatherData: imported 45475 nodes ...". Open the world map / minimap: herb and ore icons everywhere.
3. Check a few: does a marked node really stand there in game? `/arpggather` shows the status; `/arpggather import` re-imports.

> Result:

## D. New 2026-11-28 afternoon - Champion camps, Superuniques in every zone
**D1. Camps:** walk through a few monster camps (Wandering Isle is fine): each camp (about 100 yards across, 4+ monsters)
has one Champion pack; after you kill it, the camp gets a new one about 10 minutes later. Even enough? Too many / too few?
(Numbers: `Arpg.Champion.CampSize` 100, `CampMin` 4, `CampRespawn` 600.)
**D2. Never Champions:** quest givers, sparring trainees, Training Targets, story NPCs. If you still see one, tell me its name
(I add it to the exclusion list, no rebuild needed).
**D4. Rare loot:** Unique versions of rares drop their own mounts/toys/pets about a third of the time (164 items raised to 30%, e.g. Thundering Onyx Cloud Serpent reins). Too generous?
**D3. Superuniques:** on the Wandering Isle "Unique Pei-Wu Tiger", "Unique Deepscale Ravager", "Unique Darkened Horror" and
two more show up (up to 3 at a time per zone; the zone chat announces them). Every zone now has at least 5 in its pool.

> Result:

## C. New 2026-11-28 midday - 999 stacks, companion class trainer, professions, camera
Live after the next server restart (I'll ask before restarting - you're online). The camera part works now: type `/reload`.

**C1. Camera** (works now): `/reload`, then scroll out: about twice as far as before. `/arpgcam` shows the values;
`/arpgcam 3` (or 2, 4...) sets another distance factor if 4 feels too far.

**C2. Stacks to 999:** loot cloth/herbs/ore: stacks grow past 20 up to 999; merging two stacks works by dragging. If the
client still says a stack is full at 20, tell me (it means the client didn't take the new size).

**C3. Companion class trainer:** right-click the companion -> **Class trainer**: reset specialization, reset talents (the
game's own confirm box), Learn Dual Specialization (level 30+, 10 g), Proving Grounds (90), **Learn a new profession**.

**C4. Professions:**
1. Companion -> Class trainer -> Learn a new profession -> pick any you don't have (also a 4th, 5th...): you keep the others.
   Morda: Leatherworking was saved as a skill without its spell (that's why its icon is a "?"); it shows in that list too -
   learning it there fixes it and keeps the points.
2. The game's own "abandon profession" button is now refused (chat says how to really drop one: `.professions abandon <name>`).
3. Higher ranks (Journeyman at 50 and up) and recipes: the normal profession trainer, for every profession.
4. **Question:** which professions did Morda lose, and roughly when? (Morda's last saves only ever had Leatherworking; from now
   on every learned/removed profession is logged, so if it happens again I can see exactly what did it.)

> Result:

## B. New 2026-11-28 (built overnight) - shrines, Treasure Goblins, rifts (charms confirmed)
Start `Wow-64-all.exe` fresh: ArpgUI got a new file (rift timer), and the new items come from the server (no patch needed).
Any character works; Nordana is fine. Commands below use Nordana; swap in your character's name.

**B2. Shrines**
1. `.arpg shrine spawn Nordana` (random) or `.arpg shrine spawn Nordana 6` (Fortune). A Pandaren shrine appears in front of you.
2. Click it: you get a buff for 2 minutes and the shrine disappears. Check the buff tooltip shows the right number
   (Frenzied 20% haste, Combat 15% damage, Protection 20% less damage, Fleeting 30% speed, Enlightened 25% XP, Fortune).
3. While clearing, roughly every 100 kills a shrine appears by itself at a corpse (at most one per 4 minutes).

**B3. Treasure Goblin**
1. `.arpg goblin spawn Nordana`: a Treasure Goblin appears about 15 yards away ("A Treasure Goblin appears!").
2. Hit it: it runs. Let it run 30 seconds: "escaped through a portal", gone. Spawn another and kill it fast: gold, 4+ gear
   items, essences, maybe a charm or catalyst.
3. In the wild it shows up about once per 250 kills (at most every 10 minutes). Does it run sensibly, or get stuck on walls?

**B4. Rifts** (any level; the Deadmines or a Pandaria dungeon)
1. Right-click your companion -> **Open a Rift (your key: 1)** -> "Rift level 1". (Or type `.rift open 1`.)
2. Enter a 5-man dungeon: chat says "Rift level 1 opened: par time 25:00 ...", and a timer line shows at the top of the
   screen (ArpgUI).
3. Kill the last boss: "Rift level 1 complete in mm:ss: key +N". Reward items go into your bags. `.rift info` shows your key.
4. Try a higher level: monsters get tougher (+10% health and +7% damage per level, compounding); from level 2 a run is
   Fortified (tougher trash) or Tyrannical (tougher bosses).
5. Feel: par times OK? Rewards worth it?

> Result:

## A2. New 2026-11-27 22:05 - starting quests for new race/class pairs (Nordana)
1. Nordana: go to Ilthalaine (or Melithar Staghelm): "Simple Sigil" is offered - take it, it's done at once.
2. Hand it in to Alyissia (the Warrior trainer in Aldrassil): "Learning New Techniques" - also done on accept; hand it in.
3. "Priestess of the Moon" follows, and the rest of Shadowglen as usual.
4. Any other new race/class character later (e.g. a Human Shaman in Northshire): Marshal McBride should offer "Beating Them
   Back!" at level 1.

> Result:

## A. New 2026-11-27 20:45 - class abilities with any weapon (patch installed 21:12: start `Wow-64-all.exe` fresh)
1. A Rogue with a **two-handed sword** (`.additem 2489`): Backstab, Mutilate (with no off-hand weapon), Dispatch, poisons and
   Shiv all work; none is red on the action bar.
2. A Shaman with a **staff** (`.additem 2132`): Lava Lash works without an off-hand weapon.
3. Still needed: Shield Slam needs a shield; Hunter shots need a bow, gun or crossbow.
4. ~~Hunter shots without a ranged weapon?~~ - answered "keep the requirement".

> Result:

## 1. New 2026-11-27 08:15 - start `Wow-64-all.exe` fresh (the addon got new files)
1. **Corpse loot preview** (replaces the old "loot names on the corpse" check): companion off (L), kill something with a
   green/blue: hovering the item in the loot window shows its affix lines; after looting, the bag item has exactly the same lines.
2. **Blank bases - drops:** `.arpg config set Arpg.Blank.DropChance 100`, `.tele goldshire`, `.arpg champion make Lokund 299`,
   kill the pack: the green/blue items are blanks - tooltip: main stat + Stamina, then the affix lines (green 2, blue 3), and
   the yellow line "Blank base: always rolls the most affixes for its quality." Afterwards `.arpg config set Arpg.Blank.DropChance 10`.
3. **Blank bases - companion:** `.additem 700010 50` (essences), right-click the companion -> "Blank bases for essences" ->
   Chest -> Blue: 15 essences are taken and a leather Agility chest (rogue) with 3 affixes appears.
4. Crafting (only if Lokund has a profession that makes gear): crafted gear comes out as its blank.

> Result:

## 2. Superuniques everywhere and more Champions (keep as is - your note: "need to play more to know")
Any zone has a Superunique of its own rares ("Unique <name>"); Champion packs are 5% of monsters. Note anything that feels off.

> Result:

## 3. Companion windows (one check left from the companion change)
Right-click the companion -> Reforge, Transmogrify, Void Storage: does each open its normal window?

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

## 6. ~~Rules with several real players~~ - answered "as recommended", Vale tier "highest for now"
Built (live after the next restart): highest level scales a monster; personal loot (your own corpse, mates get their own roll
in their bags; groups with 2+ real players switch to round robin); one companion each; own Champion/Superunique drops and Unique
counters; 300 bots in friends mode. **Paragon tier switch, no rebuild needed:**
`.arpg config set Arpg.Paragon.WorldTierMode average` (or `lowest` / `highest`); to keep it after restarts, set the same line in
`arpg.conf` next to the server (build/bin/RelWithDebInfo).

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
