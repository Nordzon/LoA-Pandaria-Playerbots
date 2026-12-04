# Owner checks (in game) - character: Lokond

Work top-down; write the result under each section (`> Result: ...`; "ok" or "no: what happened" is enough). Always start
the client as **`Wow-64-all.exe`** (stock `Wow-64.exe` ignores our patch: plain blues, no new race-class pairs). Commands go in
the chat box exactly as written.

**Confirmed and removed:** 2026-12-04: Battle Caster on Lorida (AW, "works great"). 2026-12-03: no more "?" items (AU, login push: "All back! Good stuff"). 2026-12-02: yellow quest arrow (AK, "simply great"), launcher teleport (AL). charms + Charm Pouch (B1, "working really well"), companion + dialogue, salvage/catalysts, Champion/Unique tags and drops, Paragon, professions panel,
any weapon, character creation, catalysts, potion effects, mount purchase, client patch retest (0b), loot beam + Champion
glow (2), mount vendor window (4), potion tooltip (5), blank bases use (7). 2026-12-01 confirmed and removed: smaller shrines (Y "perfect size"), ground mechanics (X "loving it"), prices x3 + drop tables (W "may tune later"), potions v2 / account professions (U), shield + filter presets (T), no soulbound (S), low-level gear (R), "of Speed" (Q), ArpgUI alerts (P), quest loot (N), friendly Superuniques / goblins (M), Superunique squares (L), no level-up glow (K), loot filter rules (I), auction lines + respec (G), companion professions (F), gathering map (E), Champion camps (D), 999 stacks / trainer (C), shrines / goblins / rifts (B), any-weapon abilities (A), add-on files (1), Superuniques everywhere (2), companion windows (3), multi-player rules (6).

## 0. Handy commands
| What | Command |
| --- | --- |
| Set level (1-90) | `.character level Lokond 20` |
| Gold (6000 g) | target yourself, then `.modify money 60000000` |
| Teleport | `.tele goldshire`, `.tele stormwind`, `.tele ValeofEternalBlossoms` |


## BA. New 2026-12-04 - Vow window + 14 new Vows (start the client fresh: new add-on file + client patch)
1. Companion > **Vows (powers with a price)**: a window opens (not the old menu). Two slots on top, tabs General / Healer /
   Damage over time / Mana / Mechanics, each Vow with icon, boon, price (red). Click one, then **Swear in slot 1**; **Give up**
   on the slot. `/vows` opens it too.
2. On Nordok (hunter): the **Mana** tab is greyed ("needs a spec that uses mana"); **Overdrive** (Mechanics) works for him.
   On Lorida (priest): Mana Vows can be sworn, Overdrive is greyed.
3. **Pyre**: crits now hit for 170% and explode for 35% (no more -10% crit chance). **Executioner** +30%. **Zealot** heals only
   other group members (solo: nothing). **Spellward**: -15% magic damage taken, -10% max health.
4. Try a few Mechanics Vows: **Spellstride** (Lorida: cast Smite while running), **Flanker** (rogue: Backstab from the front),
   **Ravenous** (kills heal ~8%), **Chain Reaction** (killing blow jumps), **Charger** (Charge in the spellbook), **Overdrive**
   (Moyrok: runic power / runes faster), **Blood Magic** (Lorida: spells cost half the mana, health pays the rest).
> Result:

## AZ. New 2026-12-04 - Moyrok (Worgen DK, level 20, Darkshire, Duskwood) for your own try-out
1. Mail (companion > Mailbox): Onyx Claymore (2H sword), Darkwater Talwar + Diamond Hammer (one-handers), 7 strength mail pieces (no plate at this level), 50 gold.
2. 34 Alliance flight paths (Stormwind, Ironforge, Darnassus, Exodar, levels 1-20 zones, Duskwood).

## AY. New 2026-12-04 - Gunslinger on Nordok (Orc hunter, level 20, Splintertree Post, Ashenvale)
1. Nordok's mail (companion > Mailbox): Reef Axe (blue, 3.6 speed) and Slayer's Battle Axe (green, agility), 7 agility leather pieces, 50 gold. Equip the Reef Axe (it replaces the bow).
2. Companion > Vows > Vow 1 > **Gunslinger** (rifle icon, -15% haste).
3. (Client patch reinstalled 07:13: the client blocked shots with an axe - "Must have a Axe equipped"; Hunter shots now have no weapon requirement on the client, the server checks.) Shots with the axe reach only 8 yards (`Arpg.Vow.GunslingerRange`): from further away "Out of range" (the client still lets you press it). Arcane Shot / Steady Shot / Concussive Shot work with the axe and hit as hard as the axe; Auto Shot stays off. Optional: Reaver in slot 2 is level 80 only.

## AX. New 2026-12-04 (overnight) - all the Vows (list: docs/VOWS.md); client patch reinstalled
1. Companion > Vows: 28 Vows to pick from, each with its own buff (name, icon, tooltip with boon and price).
2. Try a few in play: Tumbler (you get Roll: short roll + speed burst), Warden (you get Hammer of Justice as Shackle), Reaver / Arcing
   in a pack (splash numbers), a healer one on Lorida (Martyr's Oath: your heals on others +30%), a DoT one on a caster (Lingering).
3. Bots now take Vows too (tanks Juggernaut, others from small pools) - you may see their buffs when you inspect them.
4. Gunslinger (29th Vow) on a Hunter with a melee weapon: Arcane Shot / Steady Shot etc. fire and use the weapon's damage (Auto Shot
   still needs a bow / gun). Without the Vow the shots are refused.

## AV. New 2026-12-03 - Vows, first slice (after the next rebuild + **client patch reinstall**, client closed)
0. Reinstall the client patch: close WoW, `py -I arpg/client-patch/build-client-patch.py --install` (or ask me).
1. Companion > **Vows (powers with a price)** (level 20+): Vow 1 > Glass Cannon. One buff named **Glass Cannon** (cannon icon), tooltip
   "+20% damage done. Price: +20% damage taken, -15% maximum health."; character sheet: more damage, less health.
1b. Without a Vow, the companion says so in a chat bubble about once a minute (out of combat).
2. Switch to Juggernaut (no cooldown while testing): more armour, slower, less damage; stuns on you are shorter.
3. Bloodbound: hits heal you a little; a heal from another player restores 30% less.
4. Log out and in: the Vow and its buffs are back. Die and resurrect: the buffs come back within 2 seconds.
5. On a level-80 character the second slot opens.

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
