# Owner checks (in game) - character: Lokond

Work top-down; write the result under each section (`> Result: ...`; "ok" or "no: what happened" is enough). Always start
the client as **`Wow-64-all.exe`** (stock `Wow-64.exe` ignores our patch: plain blues, no new race-class pairs). Commands go in
the chat box exactly as written.

**Confirmed and removed:** 2026-12-29: bag upgrades show their new slots at once (EJ, "the upgrade now happens live in Bagnon, good stuff!"). 2026-12-11: fast crafting (CA, "smelting works, way faster now"). 2026-12-04: Gunslinger on Nordok (AY: axe shots, 8 yd "Out of range", normal range with a bow), Vow buffs go when you change Vows; Moyrok set up (AZ). Battle Caster on Lorida (AW, "works great"). 2026-12-03: no more "?" items (AU, login push: "All back! Good stuff"). 2026-12-02: yellow quest arrow (AK, "simply great"), launcher teleport (AL). charms + Charm Pouch (B1, "working really well"), companion + dialogue, salvage/catalysts, Champion/Unique tags and drops, Paragon, professions panel,
any weapon, character creation, catalysts, potion effects, mount purchase, client patch retest (0b), loot beam + Champion
glow (2), mount vendor window (4), potion tooltip (5), blank bases use (7). 2026-12-01 confirmed and removed: smaller shrines (Y "perfect size"), ground mechanics (X "loving it"), prices x3 + drop tables (W "may tune later"), potions v2 / account professions (U), shield + filter presets (T), no soulbound (S), low-level gear (R), "of Speed" (Q), ArpgUI alerts (P), quest loot (N), friendly Superuniques / goblins (M), Superunique squares (L), no level-up glow (K), loot filter rules (I), auction lines + respec (G), companion professions (F), gathering map (E), Champion camps (D), 999 stacks / trainer (C), shrines / goblins / rifts (B), any-weapon abilities (A), add-on files (1), Superuniques everywhere (2), companion windows (3), multi-player rules (6).

Quest checks (quest passes, quest givers, rides, vehicle quests) are in `docs/OWNER-CHECKS-QUESTS.md` (optional, owner 2026-12-11).

## 0. Handy commands
| What | Command |
| --- | --- |
| Set level (1-90) | `.character level Lokond 20` |
| Gold (6000 g) | target yourself, then `.modify money 60000000` |
| Teleport | `.tele goldshire`, `.tele stormwind`, `.tele ValeofEternalBlossoms` |


## EW. New 2027-01-02 - faster escorts (m84)
1. Any escort quest: the NPC runs at your pace instead of walking, and it looks natural (no stutter)? > Result:
2. Fall behind on purpose (or stop to fight): it slows down and waits, then runs on when you are back? > Result:
3. Ambushes: still manageable now that they come sooner (`Arpg.Escort.MaxSpeed` lowers the pace)? > Result:

## EV. New 2027-01-01 - the Gauntlet (m83)
1. Right-click the companion -> "Enter the Gauntlet": does it feel right (cramped, 10 in a row, the next one easy to find)? > Result:
2. Any opponent stuck in a wall, far too big, or shapes you cannot dodge in the tunnels (which one, which chamber)? > Result:
3. Ore / herbs in the chambers reachable and of your level? > Result:
4. Die once: back at the entrance, opponent healed, fair? > Result:
5. Afterwards "Leave the Gauntlet": back where you were? > Result:
6. Outland at 72: kills and Superuniques pay full XP now (ten times as much as before)? > Result:

## EU. New 2027-01-01 - mounting in combat (m82)
1. Open world, in combat, nothing hitting you: does the mount button work (ground and flying)? > Result:
2. A monster hits you during the cast: cancelled? > Result:

## ET. New 2027-01-01 - server crash at a standstill (m81)
1. Fight the Beryl Mage Hunters again with the companion out: no disconnect? > Result:

## ES. New 2027-01-01 - green quest rewards above 60 (m80)
1. The next green armour / weapon reward in Northrend: item level 182 (not 58-64), with affixes? > Result:

## ER. New 2026-12-31 - weapon blanks (m79)
1. The Willbreaker: 25 Intellect, 190 spell power (was 129 Intellect), affixes still there? Greatstaff of the Leviathan: 42 / 190? > Result:

## EQ. New 2026-12-31 - rogue with a shield (m78)
1. Rogue with a shield: Shiv usable, Mutilate / Killing Spree show two hits, off-hand hits between your auto attacks? > Result:
2. Damage against two weapons: about right? (`Arpg.Rogue.ShieldStrikeChance` / `ShieldStrikePct`, 50 / 50) > Result:

## EP. New 2026-12-30 - Jackpot drops (m77)
1. About 1 in 100 kills: a yellow "Jackpot!" chat line and one more blue / purple / Unique item. Often enough, not too much? > Result:

## EO. New 2026-12-30 - no more Hardened Steel Warhammer (m76)
1. Blue weapons that drop at 70: item level 115 (or close) with Intellect, different weapon types? > Result:

## EN. New 2026-12-30 - crafting without tools (m75)
1. After a game restart, open Blacksmithing at an anvil without a Blacksmith Hammer: no hammer listed, crafting works? > Result:
2. Same for one recipe of another profession (Enchanting without a rod)? > Result:

## EM. New 2026-12-30 - "of the Archmage": spell power as an affix (m74)
1. Weapons, shields and held items can roll "+N Spell Power" (about 60-85 at your level, staff about 145). Line readable, amount fair? > Result:

## EL. New 2026-12-30 - blue / epic quest rewards stay the real item, with affixes (m73)
1. Hand in "The Ultimate Bloodsport" for the Nesingwary Safari Stick: 176 spell power still there, plus 3 affixes? > Result:

## EK. New 2026-12-29 - Starburst instead of the big red cone (m72)
1. Unique Voidhunter Yar: six cones + blast, then "SWAP" and a second wave into the gaps. Fair in melee and at range? > Result:
2. Too fast or too slow? `.arpg config set Arpg.Mechanic.StarburstWaveMs 2500` (ms) > Result:
3. The rectangle is now Crossfire: beams, beams across, grid, each where you stand by then (small skill: one grid). Fair? > Result:

## EI. New 2026-12-29 - Salvaged Essence for quests (m70)
1. First login of each character: a chat line with the essence for its earlier quests (Ranira about 3,190), in the bags or the mail. > Result:
2. Every quest handed in gives 10. > Result:
3. A quest you can hand in over and over pays once a day (chat line on the second hand-in). > Result:

## EH. New 2026-12-28 - Malefic, Cruel on off hands (m69; restart the game client first)
1. Malefic drops on main-hand and off-hand items: green line "+X% spell damage and healing", name ends in "of Malice" or shows a proper line. > Result:
2. With Malefic worn, spell tooltips show higher numbers and the demons hit harder too. > Result:
3. Cruel shows up on shields, books and off-hand weapons. > Result:

## EF. New 2026-12-28 - break down catalysts (m67)
1. Right-click the companion, "Break down catalysts": 1 Greater gives 3 Lesser, 1 Grand gives 3 Greater, one or ten at once; the page stays open. > Result:

## EE. New 2026-12-28 - cooldown reduction (m66), pets and friendly NPCs (restart the game client first)
1. ~~Spell tooltips show your real cooldowns and recharges~~ > Result: ok (owner 2026-12-28, "all working!")
2. Use both charges: does the button's recharge timer match (about 13 s each)? > Result:
3. Kayra Longmane's escort: pets and imps leave her alone at the ambush. > Result:

## ED. New 2026-12-27 - XP in upscaled zones (m65)
- Mordo in Eastern Plaguelands: a Superunique about 8,900 (x2 rested), an ordinary monster of your level 555 (x2 rested)? Is x7 enough now?

## EC. New 2026-12-27 - corpses that stay lootable but empty (m64)
- Anywhere, with the companion on or off: does every corpse stop sparkling once its window is empty? If one does not, stay there and tell Claude.

## EB. New 2026-12-27 - herbs, ore, leather and cloth of your level (m63)
- Mordo in Eastern Plaguelands: Fel Iron, Felweed and Dreaming Glory instead of Mithril and Sungrass, with skill-ups? Do nodes ever change in front of you?
- Skins give Knothide Leather and humanoids Netherweave? Too few or too many old nodes left? `.arpg config set Arpg.Nodes.KeepPct 20`

## EA. New 2026-12-27 - Flametongue with a shield (m50)
- Korin, shield on, cast Flametongue: a notice mid-screen and a chat line say the shield has it already; the cast still works?

## DZ. New 2026-12-27 - copy the loot filter (m62)
- Right-click L, "Copy from...": pick a character of the same account, or type any other name (e.g. Mordina), then Copy. Same rules, order and ticks?

## DY. New 2026-12-26 - Superuniques out of the water (m61)
- Zangarmarsh or another wet zone: do they all stand on dry land, at spots you can walk to?

## DX. New 2026-12-26 - purples that deserve the colour (m60)
- The next purple of a Superunique, Champion, Goblin or Rift at 61-69: item level 115+ and better than your blues?

## DW. New 2026-12-26 - monster spells toned down (m59)
- As the warlock tank on +5: bolts about 380-710 instead of 760-1420? With the shaman: does pulling two casters feel fair, not boring?
  Live: `.arpg config set Arpg.Scale.SpellDamagePct 1:100,40:100,50:70,60:60,63:60,70:35,80:42,85:100` (your level: %) and
  `.arpg config set Arpg.Scale.SpellExtraLevelPct 50` (how much the slider counts for spells).
- On a level 85-90 character: old spells (Shadow Bolt, Fireball) now do about 6% of a damage dealer's health instead of 2%. Noticeable, not
  deadly? Live: `.arpg config set Arpg.Scale.SpellFormulaPct 1:100,83:100,85:170,88:300,90:330`.

## DV. New 2026-12-26 - shapes follow the terrain (m58)
Needs the new client patch (restart the client). On a slope or next to a bump: `.arpg test shape <your char> checkers 78 15`, then `x 30 15`, `circle 16 15`.
- Any gaps or brighter strips on the slope, also with the small and the very big shape? Live: `.arpg config set Arpg.Mechanic.LayerSpacing 3.0` (gaps) or `3.6` (strips).
- Is the red spill outside the squares gone while they fill?
- In a fight on a slope: hit where it is painted, safe where it is not? Old way to compare: `.arpg config set Arpg.Mechanic.Layers 0`.

## DU. New 2026-12-26 - Superunique health slider + warnings higher up (m57)
- `/difficulty` (or the D button): row "Superunique health", 100-200%. Is 200% worth the longer fight (XP and essences x2, 4 items, Unique x2)?
- Skill warnings now hang near the top. Wrong place? `/arpgmech move`, drag the box, `/arpgmech move` again. `/arpgmech test` shows one.

## DT. New 2026-12-26 - four more movement skills (m56)
As DR: `.arpg superunique mechanic <your char> hook 0` (also `headwind`, `carousel`, `trade`).
- Hook: 2 seconds enough to sidestep? Yanked to the monster, not through it? Live: `Arpg.Move.HookMs`.
- Headwind: does the ring of fire read as a wall? Carousel: smooth drag around it, or jerky? Live: `Arpg.Move.HeadwindSpeed`, `Arpg.Move.SpinSpeed`.
- Trade Places: do you both swap cleanly, camera all right, enough time to run behind it?

## DS. New 2026-12-26 - four triangles (m55)
`.arpg superunique mechanic <your char> triangle 0` (big) or `triangle s` (small, 2.5 s) next to a living Superunique.
- Four triangles around it, one at you? Gaps wide enough close to the monster, and big enough now?
  One triangle as before: `.arpg config set Arpg.Mechanic.FourTriangles 0`.

## DR. New 2026-12-26 - Superuniques that move you (m54)
Stand 5-10 yd from a living Superunique, then `.arpg superunique mechanic <your char> undertow 0` (also `crosswind`, `shockwave`, `displace`).
- Undertow / crosswind: do you drift, can you still walk against it, and does it stop when the cast ends or you kick it? Too strong or too weak?
  Live: `.arpg config set Arpg.Move.PullSpeed 3.5`, `Arpg.Move.WindSpeed 2.5`.
- Shockwave: thrown back about 12 yd, not over a ledge? Displace: does the blink feel fair, enough time to find a gap?

## DQ. New 2026-12-26 - bigger ground shapes (m53)
Restart the client first (new patch). Draw them without a fight (art only, 15 seconds): `.arpg test shape <your char> checkers 78 15`,
then `cones 30 15`, `spiral 60 15`, `meteors 72 15`, `doublex 30 15`.
- Do the board, the loops, the circles and both crosses look right, and are the lines thin enough?
- In a fight: can you find a safe spot in time, also in the fast (2.5 s) versions? Too hard close to the monster with the double cross?

## DP. New 2026-12-26 - 20 more Uniques (m52)
Needs the new client patch. Make one with `.arpg test unique <your char> <7-26> 5` (list: openspec/changes/m52-unique-batch/proposal.md).
1. Emberfall Spire (14) on a caster: does the meteor come often enough, and is the red circle clearly yours and not a monster's?
2. Cloak of the Near Miss (19): step out of a Superunique's red zone late. Does the Near Miss buff show?
3. Too strong or too weak: Windfang (8), Gravedigger (11), Grips of the Pack Lord (22), Legguards of the Long Hunt (24)?

> Result:

## DO. New 2026-12-26 - in-game guide (m51)
Restart the client (a new addon is not found by /reload). Click "?" by the minimap or type `/guide`.
1. Does the window look right (text readable, nothing cut off, scrolling, search)?
2. Is anything wrong, missing or too long?

> Result:

## DN. New 2026-12-25 - Enhancement with a shield (m50)
1. One-hander + shield: does the damage feel close to two weapons, and do Maelstrom stacks come often enough? (Tuning: `Arpg.Shaman.Shield*` in arpg.conf, then `.arpg reload`.)
2. Flame Shock, then Lava Lash in a group: does Flame Shock spread?
3. When you block, does the attacker take a small fire hit (Flametongue Attack)?

> Result:

## DM. New 2026-12-25 - Enhancement spell power follows the weapon (m49)
Enhancement shaman: swap a plain weapon for one with Cruel. Spell power on the character sheet and Lightning Bolt go up within a second or two?

> Result:

## DL. New 2026-12-25 - flying and quest drops (m46, m47)
1. Demonology, imps and loot companion out: mount a flying mount (all go), land (all come back)? On a ground mount they stay.
2. Bonechewer Blood: about every third orc now?

> Result:

## DK. New 2026-12-24 - height rule (m44)
In a fight on uneven ground: safe when you climb out of the red, hit when inside it? If you are hit just outside the red:
`.arpg config set Arpg.Mechanic.HitHeight 2` (2.5 now). (The contour line was switched off, m45 archived.)

> Result:

## DJ. New 2026-12-24 - shapes that fill up (m44; start WoW fresh, the client patch is new)
1. Fight a Superunique or a Wailing Caverns boss: does the fill reach the edge when the cast ends, and does the cone / lane fill from the monster?
2. Do checkers, X, meteors and nova keep their gaps clear, and do the small pieces lie flat (also on a cave floor)?
3. Strength: outline 75, fill 25. Live (as ARPGADMIN or ask Claude): `.arpg config set Arpg.Mechanic.ShapeOutlinePct 60`, `Arpg.Mechanic.ShapeFillPct 15`,
   `Arpg.Mechanic.ShapeFillLeadMs 300` (full a little earlier), `Arpg.Mechanic.ShapeFill 0` (no growing), Lobs: `Arpg.Lob.ShapeOutlinePct`,
   `Arpg.Lob.ShapeFillPct`, `Arpg.Lob.PoolFillPct`. To keep a value, put it in `arpg.conf`.

> Result: 2026-12-24: "working extremely well so far, visual clarity is amazing for dodging". Not mentioned: split shapes, cave floor, strength.

## DI. New 2026-12-23 - our own ground shapes (m43; start WoW fresh, the client patch is new)
Stand outdoors first, then on a cave floor in Wailing Caverns. Art only, no damage (last number = seconds):
1. `.arpg test shape Lokond circle 16 15` - does it lie flat, follow the ground, and is it red with a bright edge? Walk from the middle to the
   edge: it should be about 8 yards.
2. `.arpg test shape Lokond cone 20 15 kick` (orange) and `.arpg test shape Lokond lane 30 15` - do they point where you look?
3. The rest: square, triangle, nova, checkers, x, spiral, halfmoon, meteors; a pool: `.arpg test shape Lokond pool 12 15 2` (last number = colour 0-5).
4. If they look right, switch them on in fights: `.arpg config set Arpg.Mechanic.Shapes 1` and fight a Superunique or a low dungeon boss.
   Do you get hit exactly when you stand in the shape? `Arpg.Mechanic.ShapeCirclePct 0` = shapes without the old circles.
If the client crashes: note which shape; everything stays off in fights until you switch it on.

> Result: 2026-12-24, on Ranira outdoors (circle, cone, lane, pool): all showed, flat, followed the terrain, cone faces with the character, size / brightness / colours right. Superunique fight: shapes followed the animations very well, safe spots easy to find, "keep them". Still open: a cave floor (Wailing Caverns).

## DH. New 2026-12-23 - harder low-level dungeon bosses (m42, after the restart)
Alone in Wailing Caverns, Ragefire, Blackfathom or the Deadmines at about its level:
1. Bosses now use a quick ground skill (kick it), a slow one (walk out), and a Lob, one every 8-12 seconds. Does the pace feel right next to
   the boss's own abilities? Do the circles lie flat on the ground in the caves?
2. Are the soft bosses' normal hits (Skum, Adarogg, Gelihast) noticeable now, and Deadmines still fair with the skills on top?
Live tuning: `.arpg config set Arpg.BossSkill.QuickPct 30` (also SlowPct, LobPct, EveryMinMs, EveryMaxMs), `Arpg.BossSkill.Enabled 0` = off.

## DG. New 2026-12-23 - "of the Bulwark" and "of Spellbane" (m41; start WoW fresh, the client patch is new)
1. Imbue a shield, ring or neck from your bags: both suffixes are on offer. The tooltip says "-9% physical damage taken" (or magic).
2. Farm a little: shields, rings and necks drop with them. Too common, too rare, about right?
3. With a few on you, does a dungeon feel better without feeling free?

> Result:

## DF. New 2026-12-23 - a shield protects every non-tank (m40, after the restart)
1. On a DPS or healer: put a shield in the off hand (white 2129: `.additem 2129`). Character sheet, Defense: block about 25%.
2. Fight a few monsters face to face: "Block" shows up on you, also while you cast, and nothing crits you.
3. Solo a dungeon with and without it: does the shield save you, and is the damage you give up a fair price?
4. On a tank (Blood DK without a shield, Protection with one): magic-heavy bosses hit 10% softer and nothing crits you. Too easy?

> Result:

## CK. New 2026-12-12 afternoon - Superunique slows / stuns fade (m31) + Mender summon
1. Fight a Superunique that casts Frostbolt or Cone of Cold (or a stun). The first slow on you is full length; every next one
   from the same Superunique in the following 30 s lasts half as long (Frostbolt: 15 s, then 7.5 s). Is it playable now?
   Too much / too little: tell me the % (`Arpg.Superunique.CcOnPlayerPct`, now 50) or the window (now 30 s).
2. Mender Vow (44): let the Mender die, cast Summon Mender with nothing targeted. Does it still say "Invalid target"?
   (The server-side check now passes in the GM test; if the client still refuses, it is the client patch.)
> Result:

## CC. New 2026-12-12 - bigger text (ArpgUI, installed; start WoW fresh)
1. Type `/fonts quest 140` and open the quest log / talk to a quest giver: the quest text is bigger. Try 120-160.
2. `/fonts ui 115` makes the general text (buttons, lists, tooltips, the objectives tracker) bigger too; `/fonts` shows both,
   `/fonts reset` goes back. Log out and in: the sizes stay.
3. Very large quest text may need a wider quest log: MoveAnything can scale / resize the Quest Log window as well.
> Result:

## CB. New 2026-12-12 - Uldaman: Ironaya's seal opens in 4 s (m29, after the next restart)
1. In a fresh Uldaman, click the **Keystone** in the Chamber of Khaz'Mul: Ironaya should wake and the seal open about 4 s
   later (was 27 s). Too short / long: `Arpg.Script.UldamanIronayaSealMs` in arpg.conf.
> Result:

## BZ. New 2026-12-11 night - Mender Vow: a healer follower (start Wow-64-all.exe, client patch installed 22:40)
1. On a DPS character (level 20+), companion > **Vows** > Mechanic tab > **Mender** > Swear: a small faerie dragon called Mender
   follows a little behind you; your maximum health is 25% lower (the Vow buff shows Mender with a Greater Heal icon).
2. Pull a pack: it puts **Shadow Word: Pain** on the attackers (up to 3), casts **Holy Smite**, and never runs into melee.
3. Under 85% health it puts **Renew** on you early (4% of your health every 3 s for 15 s, 15 mana); under 60% it casts
   **Greater Heal** (2.5 s, 35% of your health, 35 mana). It also heals your group, pets, the Bodyguard and itself.
4. It is mostly a healer: it casts damage spells only while 70 of its 100 mana would stay left.
5. Let it die: it stays dead; **Summon Mender** (in your spellbook, 8 s cast, 30% of your resource) brings it back.
6. Tell me how it feels: too strong / too weak (heal size, damage, mana), and whether you'd like another look than the faerie dragon.
> Result:

## BY. New 2026-12-11 evening - level up an alt + copy flight paths from the companion (m27, after the next rebuild)
1. On a low alt (e.g. a new priest), right-click the companion > **Level up / catch up**: the first line shows the highest level on
   your account; below it "Raise to level 5, 10, ... " up to that level (and the level itself if it isn't a multiple of 5).
2. Pick **Raise to level 20** > confirm: you are 20 with the level's spells and talent points; the page now starts at 25.
3. **Copy flight paths from another character**: your other characters show as `Name (Class) Level XX`; pick one of the same
   faction -> "N new flight paths" in chat, and the flight master shows them. A character of the other faction copies none.
4. Also fixed on the way: Vows, the **second** Vow slot's "[change]" opened the Bags page instead (the two shared an id).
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
