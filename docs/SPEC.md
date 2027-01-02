# Pandaria ARPG — Spec (canonical)

This file is the source of truth for **what** we build. The claude.ai Doc
"Pandaria ARPG – Single-Player MoP Mod Spec" was the drafting space; if they disagree, **this file wins**.
Change this file when a decision changes, and log it in `docs/PROGRESS.md`.

Status: agreed with the owner 2026-11-15 → 2026-11-21. Numbers are starting values, tuned in play.

## 1. Vision
A relaxed single-player (later: a few friends) Mists of Pandaria 5.4.8 server on the owner's Windows PC, with a
Diablo II-style layer on top. Pillars:
1. **Loot is the reward loop.** Drops above grey roll random affixes; named Uniques come from named monsters.
2. **The world stays relevant.** Creatures near you scale *up* to your level; quests scale.
3. **Danger roams.** Champion packs and Superuniques in every zone from level 1, with must-interrupt casts.
4. **No cap on progress.** Paragon levels after 90.
5. **Dungeons scale to the party** (1–5 members, bots count) with a difficulty knob.
6. **Everything tunable** in config/SQL; `.arpg reload` applies it without a restart.
Owner is a working dad: sessions are ~2 hours; zone clearing should feel fast and rewarding.

## 2. Platform
- Core: fork of [LoA-Pandaria-Playerbots](https://github.com/1LineAtaTime/LoA-Pandaria-Playerbots)
  (TrinityCore-family C++, MoP 5.4.8 build 18414, GPL-2.0, includes `modules/mod_playerbots`).
- Native Windows build: MSVC Build Tools 2022, CMake (4.3.2 installed; repo needs ≥ 3.27.2), MySQL 8.0 (5.7/8.0–8.1 supported),
  OpenSSL 3.0–3.1.1 full (not 3.2+), Boost ≥ 1.78 static (we use 1.87.0 = upstream Windows CI; README asks ≥ 1.85; code builds with BOOST_ASIO_NO_DEPRECATED).
- No server-side Lua engine (no Eluna). Server logic = C++; tuning = SQL + config; UI = client Lua addon; visuals/data = client MPQ patch.
- Bots: **on for play from m0 (300 random bots; owner decision 2026-11-22), off when testing ARPG features** (`write-confs.ps1 -Bots off`). Bot rules, 1000 bots and the LFG hook stay in milestone 7.
- **Condensed experience** (owner 2026-11-22; reasoning in `docs/BALANCE.md`), set by `write-confs.ps1`: XP **1×** (kill/quest/explore/gathering; owner 2026-12-01 "vanilla-like, no boost"; was 1.5×, gathering 3× until 2026-11-28), **+15% movement** for all players incl. mounts (`Rate.MoveSpeed` 1.15), drops greens/blues 2×, epics 1.5×, gold 1.5×, skill-ups give 2 points, skill-up chance yellow 100% / green 50%, all 11 professions.

## 3. Architecture — where each change lives
| Layer | Where | What | How changes apply |
| --- | --- | --- | --- |
| Server module (C++) | `modules/mod_arpg/` | loot rolls, affixes, scaling, Champions/Superuniques, Paragon, dungeon scaling, loot pet/filter, GM commands | rebuild worldserver |
| Data | `modules/mod_arpg/sql/`, `arpg.conf` | affix pools/tiers, Uniques, Superunique creatures + paths, scaling tables, Paragon curve | `.arpg reload` |
| Client addon (Lua) | `arpg/addons/ArpgUI/` (junctioned into the client) | Paragon panel, affix tooltip lines (pre-patch), alerts, loot filter panel, professions panel | `/reload` in game |
| Client patch (MPQ) | `arpg/client-patch/` → built MPQ | native affix lines + names, Unique names, new spells/icons, race/class unlock | rebuild MPQ, restart client |

Hooks (TrinityCore `ScriptMgr` style; confirm in this fork): item creation / `OnLootItem` (affixes),
`AllCreatureScript::OnCreatureAddWorld` / creature update (scaling, Champions), `PlayerScript::OnGiveXP` + `OnLogin` (Paragon),
group/map-enter hooks (dungeon scaling), `CommandScript` (`.arpg …`). A missing hook = tiny `// ARPG:` patch in `src/`, listed in CODEMAP.

Every `.arpg` debug command takes an explicit character name or GUID (works over SOAP, which has no selected target).

## 4. Features

### 4.1 Loot and affixes (m2)
- Quality sets affix count: green 1–2, blue 2–3, purple 3–5. Uniques are orange (Legendary). White stays plain.
- Affixes stored in the item instance's 5 random-property enchant slots (persist automatically). Blizzard reforging untouched.
- **Affixes roll when an item is created** (not when a loot window opens) — required by the loot pet.
- Values follow the **player's** level at drop time, not the item's.
- **Typed blank bases** (owner decision 2026-11-22, BALANCE §8c, with the Item-sparse patch in m6): affixed drops become stat-less copies
  that keep only the armour type's main stat + Stamina; all other power comes from up to 5 affix lines (Uniques: 4 + power line).
  **Use (owner 2026-11-27, "all of these", change m6-blank-bases):** `Arpg.Blank.DropChance` (10%) of gear drops come as their
  blank, crafted gear comes out as its blank (crafting-wheel roll), the companion sells blanks for essences; a dropped or bought
  blank rolls the most affixes for its quality. 1,495 blanks (slot x type x quality x 10-level bracket x main stat).
  **Owner 2026-12-12:** the blank for a level is the highest bracket the character can wear (level 45 -> the 41-50 bracket),
  and bought blanks use the character's own level in every zone (drops keep the zone loot ceiling).
  **Owner 2027-01-01 (m80):** greens have a blank in every bracket up to 90 (one quality below the blue one); a quest reward never becomes a blank of a
  lower item level.
  **Owner 2026-12-31 (m79):** Intellect weapons (level 11+) carry a third line, the spell power of a real caster weapon of that item level and
  quality; spell power / bonus armour of an original no longer count towards the main stat (The Willbreaker: 129 Intellect -> 25 + 190 spell power).
- **Corpse loot preview** (owner 2026-11-27): affix values are fixed when corpse loot is planned; the loot window tooltip shows
  the lines (ArpgUI, `.lootinfo data`), identical to the picked-up item.
- **Level-appropriate loot with a zone ceiling** (owner 2026-11-22, to build in m2): when a drop's required level is more than
  `Arpg.Loot.SubstituteGap` (5) below the loot level, it is swapped - before affixes roll - for an item of the same slot,
  quality and armour type whose required level is closest to the loot level. **Loot level = min(player level, zone max level
  + `Arpg.Loot.ZoneCeilingMargin` (15, = the scaling cap))**, and affix values follow the same loot level. So a level-60 in Elwynn (zone 3-10)
  gets level-25 loot: farming low zones stops paying, which prompts moving on. Quest reward items use the quest zone's
  ceiling the same way. Catch-up for players who are far behind: the scaled dungeons (m5, level selector). Dungeons and
  raids use their chosen/scaled level instead of the zone ceiling. Zone level ranges come from a data table
  (`arpg_zone_level`, filled from the client's AreaTable/quest levels), editable in SQL.
- **World scaling cap per zone** (owner 2026-11-22): open-world monsters scale to the player's level but at most
  `Arpg.Scale.ZoneCapAbove` (15) levels above the zone's normal max level (`arpg_zone_level`). **Vale of Eternal Blossoms
  (zone 5840), the endgame hub, has no cap** (`Arpg.Scale.UncappedZones` = 5840, comma list). Upward-only rule unchanged.
- **Paragon grind** (owner question 2026-11-22, plan for m4/m5): monster levels stay at 90 (above it the level-based
  formulas - hit chance, XP, stats - break). Instead (a) **open world (Vale): a world tier** that grows with the player's
  Paragon level: +`Arpg.Paragon.WorldTierPct` (2)% monster health and damage per Paragon level up to a cap, more Paragon XP
  and more Champions/Superuniques - the endless solo farm; (b) **raids and scaled dungeons: the structured ladder** (tier
  multipliers, Paragon-gated Ascended affix tiers T6-T8, best loot; BALANCE §6/§12), with per-boss controls.
- **Paragon and the open world** (proposal, m4): quests at 90 give Paragon XP; Paragon raises the open-world loot tier the way
  it does in raids (BALANCE §12).
- Tables: `arpg_affix` (name, kind, stat/effect, allowed slots, weight), `arpg_affix_tier` (T1–T5 ranges, unlock level).
- Per item: ≤ 3 prefixes, ≤ 3 suffixes, ≤ 5 total, no duplicates.
- Smart loot: main-stat suffix matches the player's spec `Arpg.Loot.SmartLootPct` (70%) of the time.
- **No weak blues (m76, owner 2026-12-30):** after the swap, a blue / purple below `Arpg.Loot.WeakPct` (70) % of a usual blue's item level becomes the
  blank of its slot and main stat (no caster one-hander exists between 57 and 78).
- **Jackpot (m77, owner 2026-12-30):** any monster killed (no critters) has a 1% chance to drop one more item, 80 blue / 17 purple / 3 Unique, rolled
  for each real player near; kills by pets and party bots count (`Arpg.Jackpot.*`).
- **Spec-weighted drops (owner 2026-11-28):** gear drops swap to your spec's main stat + class armour type 65 % (`Arpg.Loot.SpecDropPct`), another spec's main stat of your class 25 % (`ClassDropPct`), 10 % as dropped. **Proc scale (owner 2026-12-10, change `m24-exotic-crafting`):** every proc line rolls in its rank's window (`arpg_proc_rank`, rank from tier T1-5 = 1-5, Ascended = 6, or from the crafting bracket): on-hit/cast 20-30% .. 70-80% chance, damage 50 .. 150% of max(attack power, spell power) (+-10%, `Arpg.Proc.DamageVariancePct`); DoT-tick procs (Withering, Blighted, of Contagion) 10-15% .. 35-40%, damage 40 .. 120%; heal procs 30-40% .. 80-90% (HoT ticks roll at half chance). Chances stack to 100%. Crushing Blow rolls a damage % too: it multiplies its health share (owner 2026-12-11). One **global proc cooldown** (`Arpg.Proc.GlobalCooldownMs` 1000) covers all procs, crushing blow and heal procs: procs roll in random order and the first that fires starts it. Old proc lines move to this scale at startup.
- Tiers unlock at player level: T1 1, T2 15, T3 35, T4 60, T5 85. Higher quality, Champion kills (+1 tier), magic find shift rolls up.
- Flat stat values are a share of **B** = stat budget of an epic item in that slot at the player's level (from the core's item stat tables).
  **Calibrated to real items** (2026-11-22, BALANCE §16): a stat affix is a share of the matching stat line on a real blue of the
  player's level and slot (blue main line = 43% of B, best secondary 34%, stamina 50%). T1 = 30–45% of that line, T5 = 85–100%
  (a T5 roll equals a full blue stat line); Ascended T6–T8 go above it. Tiers in between are linear.
- Sell value: `template price + affixCount × playerLevel × Arpg.Loot.SellCopperPerAffixLevel` (200) → ~350–500 g/h of normal play at 90 (needs a small `// ARPG:` hook in the vendor sell handler).
- Bots: `Arpg.Loot.AffixBotItems = 0` (bot gear vanilla). In a group, bots never roll Need (owner 2026-11-27; `AiPlayerbot.LootNeedRollLevel` 1 turns their Need into Greed), so the player wins any Need roll.
- **Display:** all affix effects are applied server-side at their exact value. A stat affix also shows natively when the client
  has a fixed-amount `SpellItemEnchantment` within ±5% of the roll (measured: client rows only reach ~46 main stat, so mostly low levels). Other affixes work server-side from day one; ArpgUI adds their tooltip lines (server sends
  affixes via addon messages). With the client patch (m6, or m2 if the MPQ-loading spike succeeds), the pipeline generates
  one enchant row per (affix, value) from `arpg_affix_tier` → every affix is a native green tooltip line; items get D2-style names.

**Affix pool v1** (24 affixes; "Native" = shows without addon/patch):

| Affix | Kind | Effect | Slots | T1 → T5 | Weight | Before patch |
| --- | --- | --- | --- | --- | --- | --- |
| Deadly | Prefix | Critical strike | Any | 30–45% → 85–100% of a blue's secondary line | 100 | Native |
| Swift | Prefix | Haste | Any | 30–45% → 85–100% of a blue's secondary line | 100 | Native |
| Masterful | Prefix | Mastery | Any | 30–45% → 85–100% of a blue's secondary line | 100 | Native |
| Precise | Prefix | Hit | Any | 30–45% → 85–100% of a blue's secondary line | 60 | Native |
| Keen | Prefix | Expertise | Any | 30–45% → 85–100% of a blue's secondary line | 60 | Native |
| Vampiric | Prefix | Life leech, % of damage dealt | Weapon, ring | 0.5% → 3% | 20 | Addon |
| Thirsty | Prefix | Health on hit, % of max health | Weapon, gloves | 0.2% → 1% | 40 | Addon |
| Slayer's | Prefix | Damage vs Champions and Superuniques | Weapon, amulet, ring | 2% → 12% | 40 | Addon |
| Blazing / Shocking / Freezing | Prefix | Chance on hit: Fire Nova / Chain Lightning / Frost Nova (existing spells, level-scaled) | Weapon | 2% → 6% | 20 | Addon |
| of the Titan | Suffix | Strength | Any | 30–45% → 85–100% of a blue's line | 100 | Native |
| of the Wind | Suffix | Agility | Any | 30–45% → 85–100% of a blue's line | 100 | Native |
| of the Sage | Suffix | Intellect | Any | 30–45% → 85–100% of a blue's line | 100 | Native |
| of the Whale | Suffix | Stamina | Any | 30–45% → 85–100% of a blue's line | 100 | Native |
| of the Spring | Suffix | Spirit | Cloth, leather, jewellery | 30–45% → 85–100% of a blue's secondary line | 40 | Native |
| of Evasion | Suffix | Dodge | Armour, jewellery | 30–45% → 85–100% of a blue's secondary line | 40 | Native |
| of Deflection | Suffix | Parry | Plate, weapon, jewellery | 30–45% → 85–100% of a blue's secondary line | 40 | Native |
| of Fortitude | Suffix | Bonus armour | Armour, shield | 3% → 15% | 60 | Addon |
| of Thorns | Suffix | Reflects % of melee damage taken | Chest, shield, shoulders | 2% → 12% | 20 | Addon |
| of Resolve | Suffix | Shorter stun/fear/root | Helm, chest, amulet | 4% → 20% | 20 | Addon |
| of Speed | Suffix | Movement speed (total cap `Arpg.Affix.MoveSpeedCap` 30%; on foot, mounted, swimming and flying, stacks with other speed buffs - 2026-11-29) | Boots only | 2% → 10% | 40 | Addon |
| of Greed | Suffix | Gold find | Jewellery, helm, cloak | 5% → 40% | 40 | Addon |
| of Fortune | Suffix | Magic find | Jewellery, helm, cloak | 3% → 25% | 30 | Addon |
| of Wisdom | Suffix | XP and Paragon XP | Helm, ring | 2% → 10% | 30 | Addon |
| of Plenty | Suffix | Gathering/crafting skill-up chance | Gloves, cloak | 5% → 25% | 20 | Addon |

Tuning watch-list: the 30% move-speed cap; T5 flat stats (a god-roll epic: base stats + one full blue main line + up to four blue secondary lines; see BALANCE §16).

**Affix pool v2** (proposed 2026-11-22, Diablo II-inspired; joins v1 in m2, numbers tuned in playtests). D2 names where they fit,
mapped to what MoP can do. "Spell" effects reuse existing client spells (level-scaled) so they need no client patch to work.

| Affix | Kind | Effect (D2 origin) | Slots | T1 → T5 | Weight | Before patch |
| --- | --- | --- | --- | --- | --- | --- |
| Cruel | Prefix | +% weapon damage (Enhanced Damage) | Weapon, off-hand (m69: off-hand weapons, shields and held items too) | 5% → 25% | 60 | Addon |
| Malefic | Prefix | +% spell damage and healing, demons / pets included; weapon strikes stay with Cruel; lines add up (m69, owner 2026-12-28) | Weapon, off-hand | 3% → 15% | 30, Intellect builds x3 (`Arpg.Loot.MaleficCasterWeightPct`) | Addon |
| of the Archmage | Suffix | Flat spell power (m74, owner 2026-12-30: "not built in, but allow it to roll on items as an affix"); our blanks have none of their own | Weapon, off-hand | 120-140% → 210-230% of B (one-hander at 69: ~60, staff ~145; at 90: ~1,600 / ~3,800) | 30, Intellect builds x3 (Malefic's setting) | Native |
| Socketed | Prefix | +1 prismatic gem socket (Socketed; uses the core's prismatic socket slot) | Weapon, chest, helm, legs, belt | — (1 socket) | 15 | Native |
| Venomous | Prefix | Chance on hit: poison DoT (Poison Damage) | Weapon | 3% → 8% | 20 | Addon |
| Siphoning | Prefix | Mana/resource on hit, % of max (Mana Leech) | Weapon, ring | 0.2% → 1% | 25 | Addon |
| Fanatic's | Prefix | Faster cooldown recovery, also the recharge of spells with charges (m66); ArpgUI spell tooltips show the real time | Gloves, amulet | 2% → 8% | 15 | Addon |
| Arcing | Prefix | Chance when struck: Chain Lightning on attacker (Charged Bolt "when struck") | Chest, shield | 3% → 8% | 15 | Addon |
| Lucky | Prefix | Magic find (D2 prefix form of "of Fortune"; never both on one item) | Jewellery, boots | 3% → 20% | 20 | Addon |
| Champion's | Prefix | Damage taken from Champions/Superuniques reduced (Damage Reduced) | Armour, shield | 2% → 10% | 30 | Addon |
| of the Bat | Suffix | Mana/resource leech, % of damage dealt (Mana Stolen per Hit) | Weapon, amulet | 0.5% → 2% | 20 | Addon |
| of Crushing | Suffix | Chance on hit (proc scale 20-80%): extra physical damage = 10% of the target's current health, elites / bosses / Superuniques 2.5%, x the line's damage % (50-150%), at most 3x the triggering hit (Crushing Blow; owner 2026-12-11: on bosses too, scales with damage %, tooltip shows it) | Weapon | proc scale | 15 | Addon |
| of Gore | Suffix | Chance on hit: bleed DoT (Open Wounds) | Weapon, gloves | 3% → 10% | 20 | Addon |
| of Regeneration | Suffix | Health regen per 5 s, % of max (Replenish Life) | Armour, jewellery | 0.2% → 1% | 40 | Addon |
| of Freedom | Suffix | Shorter slows/snares (Cannot Be Frozen, partial) | Boots, legs | 5% → 25% | 20 | Addon |
| of the Phoenix | Suffix | Below 35% health: heal for % of max, once per 60 s (Phoenix "when struck") | Chest, amulet | 8% → 20% | 10 | Addon |
| of Warding | Suffix | Entering combat: absorb shield, % of max health (Shield/"Bone Armor" feel) | Shield, chest, cloak | 3% → 12% | 15 | Addon |
| of the Bulwark | Suffix | Less physical damage taken (m41, owner 2026-12-23; all worn lines add up) | Shield / ring, amulet | shield 2-3% → 8-10%, jewellery 1-1.5% → 4-5% (hard maximum, Ascended too) | 40 / 30 | Addon |
| of Spellbane | Suffix | Less magic damage taken, every non-physical school (m41; adds up) | Shield / ring, amulet | shield 2-3% → 8-10%, jewellery 1-1.5% → 4-5% (hard maximum, Ascended too) | 40 / 30 | Addon |
| of Light | Suffix | +loot pet range and Highlight beam radius (Light Radius) | Helm, ring | 10% → 40% | 20 | Addon |
| of the Magus | Suffix | +% spell damage and healing (+Skills feel for casters) | Weapon, off-hand, amulet | 2% → 10% | 30 | Addon |
| of Alacrity | Suffix | +% cast speed only (Faster Cast Rate) | Cloth, jewellery | 2% → 8% | 25 | Addon |

Rare names (D2 style, m6): items with 3+ affixes get a random two-word name from `arpg_rare_name` (prefix word + suffix word,
e.g. "Doom Grasp", "Storm Mark"); items with 1–2 affixes use "<Prefix> <Item> <Suffix>". Gold/yellow name colour only with the client patch.
Rules carried over: ≤ 3 prefixes, ≤ 3 suffixes, no duplicates; Lucky and of Fortune exclusive; every "chance on hit/when struck"
affix has a per-affix internal cooldown (`Arpg.Affix.ProcIcdMs`, 1000) so fast weapons don't spam procs.

- **Caster / healer power (m10-caster-power, owner 2026-11-28):** Intellect-only affixes (`arpg_affix.item_stat` 5): of the
  Soul-Drinker (spell leech 0.5-3 %), Steady (pushback -10..-70 %, and value/10 less damage per attacker beyond the first, max 4),
  of Warding Light (self-heal shield 5-25 % of the heal), Searing/Frozen/Crackling/Hallowed (on any heal 5-35 % chance, 20-60 % of
  the heal to the target), of the Inferno/Blizzard/Tempest/Dawn (10-45 % chance, 10-30 % to all enemies within 8 yd). Vampiric
  now leeches physical damage only.

### 4.2 World level scaling (m1)
- **Monster spells (change `m59-monster-spells`, owner 2026-12-26):** direct and periodic spells of open-world monsters do
  `Arpg.Scale.SpellDamagePct` % by the victim's level (about 8% of a damage dealer's health per bolt), and the levels the slider adds count
  half (`Arpg.Scale.SpellExtraLevelPct`). Old spells on the core's level formula are lifted from 83 up (`Arpg.Scale.SpellFormulaPct`). Not in instances, not for weapon strikes or percent-of-health skills.
- Per creature, **upward only**: level = max(normal level, player level + `Arpg.Scale.LevelOffset` (0)); stats recalculated
  from creature base stats × `Arpg.Scale.HealthMod` / `DamageMod`.
- Only creatures within `Arpg.Scale.Radius` (view range) of a real player scale. High-level zones stay high level.
- A creature already in combat with a bot keeps its level until reset/respawn. Scaled creatures revert on reset/respawn when no real player is near.
- Quests scale with the player (quest level −1). Quest reward items don't scale in v1.
- Kill switch `Arpg.Scale.Enabled`. Multiplayer later: scale to the highest-level real player nearby.

- **Trash below the player (owner 2026-11-28):** open-world monsters scale to player level +1 .. -4 (2026-11-29; was -2 .. -4; `Arpg.Scale.LevelBelowMin/Max` = -1 / 4, one value per monster by its guid, never below its own level); Champions and Superuniques keep their band levels, Champion minions follow the trash rule. Dungeons unchanged.
- **Personal difficulty (m35-difficulty, owner 2026-12-16):** each character picks difficulty 0-5 (monsters near them +d levels, never more than +5 above; Champions / Superuniques band offset + d, same cap), a Champion mode (normal / fewer / duel: camp size, minions, health, damage, XP, 1 / 1-2 / 2 items) and at 90 a monster tier (one per 5 Paragon, max 10: health +25%, damage +15%, XP +30%, magic find +10% per tier, every open-world zone). With several real players near, monsters follow the **average** level / difficulty / mode / tier (was: highest level). XP for higher monsters with d > 0: health ratio x (1 + 5% x d) instead of the core's +5%/level. ArpgUI panel (minimap "D", `/difficulty`), `.difficulty`, `.arpg difficulty`; numbers `docs/BALANCE.md` §17, `Arpg.Difficulty.*`. **Rewards (m39, owner 2026-12-17):** per level +10% magic find and gold, +1% extra magic item per ordinary kill, Champion / Superunique items +2 quality points and Unique x(1+10%); Champion modes add fewer 25/25/5/x1.25, duel 50/50/10/x1.5 on Champion kills. A **separate dungeon slider** 0-5 for every 5-man dungeon (solo too; not rifts, not raids): monsters +d levels (max 5 over the players), fixed when the instance opens (group average), same rewards plus a boss extra blue (+10% x d) and a higher boss Unique ladder start (+5 pts x d).

### 4.3 Champions and Superuniques (m3)
- **Champions:** on open-world spawn, `Arpg.Champion.Chance` (2%) → Champion + 2–4 minions, every zone from level 1.
  Player level +2, ~3× health, 1.5× damage, slightly larger, glow visual. 1–2 monster affixes: Extra Strong, Extra Fast,
  Fire Enchanted (death explosion), Cold Enchanted (slow), Lightning Enchanted, Stoneskin, Arcane Caster (interruptible nuke).
  Loot: one item from the Champion drop table (below), affix tier +1. Identified by skull marker + addon alert (names need the patch).
  Variant: Treasure Goblin (flees, drops crafting materials, rare). Optional in dungeons: `Arpg.Champion.InDungeons`.
  *Implemented 2026-11-22 (step 1):* the roll happens once per creature life, the first time a real player's scaling tick sees
  it (open world, attackable, not rare/boss); the Champion's level/multipliers are pinned (the scaling tick leaves it alone);
  minions are copies of the creature at its level following it; soft affixes (Extra Strong/Fast, Stoneskin) work, the
  Enchanted/Arcane ones are picked but their spells come with task 3.2; no glow aura yet (`Arpg.Champion.VisualAura` 0 until
  one is chosen in game).
- **Champion camps (m9-champion-camps, owner 2026-11-28 "each spawn location with mobs gets a champion"):** replaces the
  2% / 5% roll (`Arpg.Champion.Chance` now 0, still usable as extra): each 100-yd square with >= 4 eligible monsters holds one
  Champion, a new one 10 min after it is gone (`Arpg.Champion.Camps/CampSize/CampMin/CampRespawn`). Never Champions:
  menu/quest NPCs, scripted story NPCs, monsters friendly to the player, critters, rares, bosses, `arpg_champion_exclude`, and
  (2026-12-16, quest pass 37) quest-scripted monsters: SmartAI that gives quest credit or reacts to an item's spell, `arpg_quest_weaken`,
  creature rows of `arpg_quest_spell_near_credit` (the Champion copy would lose those rules).
- **Health cap (owner 2026-11-28):** a template `Health_mod` above `Arpg.Superunique.MaxHealthMod` (10) counts as 10 for Superuniques and Champions (scripted event monsters / world-boss rares: Darkened Horror x272, Garr x150); stand-ins skip `Health_mod` > 3.
- **Superuniques everywhere (owner 2026-11-28 "add rare monsters - several per zone"):** zones with < 5 rares get "Unique"
  versions of their toughest hostile monsters (ids 5000+); up to 3 alive per zone (`Arpg.Superunique.PerZone`).
- **Superunique squares (m10-superunique-squares, owner 2026-11-29 "too sparse in large zones"):** on top of PerZone, each
  400-yd square a real player stands in holds one of the zone's Superuniques (at the rare's own spot in the square if any,
  else next to a monster of the square, >= 40 yd from the player); a new one 10 min after it dies; despawned after 2 min with
  nobody within two squares (`Arpg.Superunique.SquareSize/SquareRespawn/SquareLeave`, 0 = off). Names may repeat when the
  pool is used up.
- **Quest loot (m10-quest-loot, owner 2026-11-29):** gear quest rewards become their blank at the player's level on arrival
  (`Arpg.Quest.BlankRewards`); down-scaled blue/epic blanks fill every bracket without real ones (stats x1.2 per quality step),
  Strength mail up to 40; the spec pass falls back to the blank, the 10% as-dropped share keeps the class's armour type.
- **Real quest rewards (m73, owner 2026-12-30 "This is a great wand. Ideally I can also bolt on some affxes on it"):** a blue / epic
  reward with an item level of at least 85% of the blank's (`Arpg.Quest.KeepRealPct`) stays the real item, own stats and all, and
  rolls the most affixes for its quality on top. Greens and outlevelled rewards still become the blank.
- **Quest chain rewards (m14-quest-chain-rewards, owner 2026-12-01 "make questing and finishing zones worth it"):** the
  last quest of a chain of 5+ quests in one zone (each quest counts for one chain end; owner 2026-12-01 "at least 5") also gives a blank base in a random gear slot (class armour type, spec main
  stat, weapons like the one worn) at the player's level capped at the quest zone's max level, full affix roll: **blue**;
  **epic** for the longest chain per faction of every zone starting above 80 (Cataclysm + Pandaria). Not for dailies,
  weeklies, repeatables, class, profession, PvP or raid quests. Table `arpg_quest_chain_reward` (generated by
  `sql/tools/gen_quest_chain_rewards.py`, 399 quests, 21 epic; quality editable per row); the quest text says "Chain
  reward: a Blue/an Epic item at your level." `Arpg.Quest.ChainRewards` (1).
- **Less swarmy (owner 2026-11-29):** aggro radius x0.6 (`Rate.Creature.Aggro`), call-for-help radius 6 / flee-for-help 18
  (stock 10 / 30), set by `write-confs.ps1`.
- **Rare-exclusive loot floor (m9-rare-loot-floor, owner 2026-11-28):** pooled rares (and so their Unique copies) drop their own exclusive items (<= 3 sources: mounts, toys, pets, special gear) at least 30% (`arpg_rare_loot_floor` keeps stock chances).
- **Quest item floor (m46-quest-drop-floor, owner 2026-12-25):** quest-only drops of 1-30% (creatures, objects, containers, pickpocketing) drop at 30% (`arpg_quest_drop_floor` keeps stock chances).
- **Level bands** (owner 2026-11-22, `arpg_monster_band`): Champion and Superunique level offset, health, damage, affix count and ability set grow with the player's level so early characters can kill them (1-14: Champion +0 / 2.0x / 1.15x / 1 soft affix; Superunique +1 / 3.0x / 1.2x, no must-interrupt; full numbers from 35/60). Affix damage is a % of the player's max health. A Champion kill restores 20% health and power (`Arpg.Champion.HealthOrbPct`), a Superunique 40%. Table: `docs/BALANCE.md` §14.
- **Superuniques:** 1–2 per zone, **every zone**. Most data-driven (existing model + SQL ability kit, one generic C++ script);
  Pandaria's hand-scripted (MoP rare elites are good candidates). Player level +3, patrol path (`waypoint_data`),
  3–4 abilities incl. ≥ 1 must-interrupt cast. **5 minutes after one dies (`Arpg.Superunique.RespawnDelay` 300 s) a different
  Superunique from the zone's pool spawns elsewhere in the zone.** Zone + addon announce spawns.
  **Tags (owner 2026-11-22):** Champions and Superuniques are their own creature types (copies made by
  `sql/tools/gen_monster_tags.py`): "Champion <name>" with the Rare portrait (silver dragon), "Unique <name>" with the Rare
  Elite portrait; kill credit points at the original. A Champion switches to its copy in place and back on respawn.
  **Roll at the kill (owner 2026-11-22):** loot is rolled when the corpse/chest is filled; the loot window shows the final name
  ("X of the Whale", "X - <Unique>"); picking it up applies exactly that roll (values roll at pickup, they aren't visible before).
  Splash/chain procs only hit hostile, unfriendly or fighting units (neutral bystanders are left alone).
  **Targeting (owner 2026-11-22):** abilities and caster affixes go at whoever holds the monster's aggro: the player, a bot tank
  in the player's party, a pet. The full kit is used on the tank-at-the-time, damage always as a % of *that* target's max
  health. They only act while a real player is near (~100 yd).
  Loot: three items from the Superunique drop table (`Arpg.Superunique.DropCount` 3, owner 2026-12-10, change `m24b`), plus a separate Unique roll, essences and a catalyst (m33, below).
- **Kill XP (m34; owner 2026-12-26: 5 -> 7):** Superunique x7, Champion x2 of the core kill XP (`Arpg.Superunique.XpMult`, `Arpg.Champion.XpMult`); a Superunique is worth 60-106% of a typical quest from level 40, 120-170% at 10-30.
- **Full XP in old zones (m83; owner 2027-01-01: "support people wanting to level up in another zone"):** below the max level the core's cut to 10 % XP for monsters of an outgrown expansion is taken back in the open world and the Gauntlet (`Arpg.Scale.FullXpOldZones`); dungeons and Paragon XP keep the core's rule.
- **Escorts keep up (m84; owner 2027-01-02: "a massive drag otherwise"):** an NPC on its path for a player's open escort quest runs at
  the player's speed on foot (7 to `Arpg.Escort.MaxSpeed` 10 yd/s, mounts do not count), slows when he is 25 yd behind
  (`Arpg.Escort.WaitRange`) and all but stops a third further, sooner while he fights. Scenes, patrols and rides keep their pace.
  `Arpg.Escort.MatchSpeed` 0 = as scripted, `Arpg.Escort.Exclude` = single NPCs.
- **XP of scaled monsters (m65; owner 2026-12-27):** the core's flat XP amount follows the lower of the monster's and the player's level when that is above the continent's (`Arpg.Scale.XpByLevel`): Eastern Plaguelands at 64 pays as Outland.
- **Ground shapes (change `m43-ground-shapes`, owner 2026-12-23):** our own flat markers from the client patch under the circles:
  red = move out, orange = can be interrupted, Lob pools in their colour; the hit is exactly the drawn outline (up to 0.5 yd
  inside). `Arpg.Mechanic.Shapes`, on by default (owner 2026-12-24). (The 5.4.8 client CAN show shaped markings.) During the cast a fill grows inside the outline
  (change `m44-shape-fill`; split shapes piece by piece, nova rings + spiral fade in); strengths live in `Arpg.Mechanic.Shape*Pct` / `Arpg.Lob.*Pct`.
  The client paints a marker only on a slice of ground about 3.3 yd high, so shapes and Lob pools are drawn in several slices that follow the
  ground (at most two above and two below the middle one, `Arpg.Mechanic.Layers*`) and hit exactly as high and low as those reach; more than
  `Arpg.Mechanic.HitHeight` (2.5 yd) above the ground is safe (change `m58-terrain-layers`, owner 2026-12-26: a bump made fights trivial). A contour line there was tried and
  switched off (looked wrong on rough ground; archived change `m45-height-contour`).
- **Bigger shapes (change `m53-bigger-ground-shapes`, owner 2026-12-26):** checkers 78 yd (13 x 13), meteors 37 circles over 72 yd and the
  spiral (four looping legs of 30 yd) are about finding a spot inside, not walking out; the small cone is six cones (`Arpg.Mechanic.SixCones`),
  the cross around the monster is drawn twice, 45 degrees apart (`Arpg.Mechanic.DoubleCross`);
  the triangle is four triangles with their tips at the monster (`Arpg.Mechanic.FourTriangles`, change `m55-four-triangles`).
- **Starburst (change `m72-starburst`, owner 2026-12-29: "a threat to long range dps as well"):** the big cone is six cones reaching 20 yd
  past the target plus a 9 yd blast at the monster's feet; a second wave (2.5 s) hits the gaps of the first. `Arpg.Mechanic.Starburst*`.
- **Crossfire (same change, owner 2026-12-30: "rework the 'just a rectangle going out' skills as well"):** the big rectangle is three waves
  centred on the player: three beams, three across, both as a grid; the small one is one grid. Hook keeps its lane, dungeon bosses
  the old shapes. `Arpg.Mechanic.Crossfire*`.
- **Superunique health slider (change `m57-superunique-health`, owner 2026-12-26):** 100-200% health per character in the Difficulty panel;
  per 25%: +25% XP and essences, 25% chance of one more item, better quality, Unique +25%. `Arpg.Difficulty.Superunique*`.
- **Movement skills (change `m54-superunique-movement`, owner 2026-12-26):** each Superunique has one of undertow (suction, circle around it),
  crosswind (side wind that turns, checkers), shockwave (thrown 12 yd back, nova) and displace (random blink, meteors); every third ground
  skill from level 15. No stun, no own damage, always weaker than your run speed, never over a ledge. `Arpg.Move.*`.
  Change `m56-superunique-movement-2` adds hook (lane that yanks you in, then the double cross), headwind (blown towards a wall of fire),
  carousel (dragged around it, six cones) and trade places (swap, then a half-moon).
- **Ground mechanics (change `m13-superunique-mechanics`, owner 2026-11-30):** two per Superunique (one interruptible, one
  not; which goes off is random), shapes drawn only with circles of Earthquake art (circle, cone mob->player, square,
  triangle, nova with a centre circle, checkers, X, spiral, lane, half-moon, meteors); cast + countdown 5.0 s at level 10,
  0.2 s faster per 10 levels (3.4 s at 90; per-shape base `arpg_mechanic_shape.cast_ms`); first cast 4-8 s into the
  fight, then every 10-15 s; markers vanish at once when the interruptible one is interrupted;
  cosmetic explosion at the end; always aimed at the player (not a pet); hit = 90% of current health (bots full, companion
  50%); **each damage circle is 5% smaller in radius than the drawn one** - what you see is what hits, nothing hidden.
- **Drop tables (owner 2026-11-30, change `m12-drop-tables`):** each Champion / Superunique kill gives every real player in
  reach ONE item, its quality drawn at the player's level (green / blue / Unique %, linear between the points, fractional):
  Superunique 90/9/1 at 1, 80/15/5 at 50, 70/20/10 at 90; Champion 95/5/0, 90/9/1, 80/15/5. A Unique comes on a base of its
  slot (Champion: a random Unique). **No bad-luck counter** (boss ladders and crafting pity stay). `Arpg.Champion.DropTable`,
  `Arpg.Superunique.DropTable` ("1:90/9/1, 50:80/15/5, 90:70/20/10").
  **Water (m61, owner 2026-12-26):** Superuniques appear and roam at least `Arpg.Superunique.WaterDistance` (10) yards from water.
  **Purples (m60, owner 2026-12-26):** an epic of our own rolls is never below a usual blue's item level; it becomes the scaled-down
  epic of its slot (`Arpg.Loot.StrongPurples`), and resistance gear is never picked.
  **Superuniques since m33 (owner 2026-12-13):** each share = 3 guaranteed items on green / blue / purple (90/9/1 at 1,
  82/15/3 at 50, 75/20/5 at 90; a missing base falls back a quality), a separate Unique roll (1% / 5% / 10%,
  `Arpg.Superunique.UniqueTable`), 1-3 Salvaged Essences (`EssencesAtLevel1/90`) and one catalyst whose tier moves up with
  level (lesser/greater/grand 100/0/0 at 1, 60/40/0 at 30, 20/50/30 at 60, 0/40/60 at 90; `Arpg.Superunique.CatalystTable`).

### 4.3c Shrines and Treasure Goblins (owner 2026-11-28, changes m9-shrines, m9-goblins)
- **Shrines:** a real player's kill raises a shrine at the corpse with `Arpg.Shrine.KillChance` (1%), at most every
  `Arpg.Shrine.Cooldown` (240 s), gone after 180 s; open world and 5-man dungeons/rifts. Six kinds (`arpg_shrine`, 120 s):
  Frenzied +20% haste, Combat +15% damage, Protection -20% damage taken, Fleeting +30% run speed, Enlightened +25% kill XP,
  Fortune +50% magic and gold find. Each buff is an existing client spell with our amount/duration (real tooltip numbers);
  the user and the group within 40 yd get it.
- **Treasure Goblins:** an open-world kill summons one with `Arpg.Goblin.KillChance` (0.4%, cooldown 600 s), 15 yd away, the
  player's level, 8x health. It never fights, flees when hit or approached and escapes 30 s after the first hit (no loot);
  untouched it leaves after 180 s. Killed: gold (3000 copper x level), 4 affixed gear items (blue 50%, epic 10%), 6
  essences, catalyst 25%, charm 35%, Goblin's Lucky Coin 5%; mates get their own share.

### 4.3b Potions (m3b, owner 2026-11-22)
- Existing potion items (Minor .. Major Healing / Mana, Minor/Major Rejuvenation, Alchemist's Rejuvenation) heal / restore a
  **% of max health / resource**: healing 10-20% by tier; mana potions restore mana %, **energy and focus at half that %,
  rage and runic power at that %** (every class gets something); rejuvenation does both.
- **Drops by monster kind** (`arpg_potion_drop`): normal 5% tier 1, elite 15% tier 2, Champion 50% tier 3, Superunique
  always tier 5, boss always tier 6; at most one per kill; mix healing 50-60 / mana 30 / rejuvenation 10-20.
- **Stacks of 999, usable at any level, one 10 s shared cooldown** (owner: no needless inventory management). Done through
  `item_template` + Item-sparse hotfixes (`hotfix_data`, type 2442913102): the client re-reads these items from the server,
  no client patch. *Finding:* the same route can deliver custom items (typed blank bases, catalysts, essences) before m6.

### 4.4 Uniques and charms (m2/m6)
- `arpg_unique`: base item, fixed affixes, **1–2 random suffixes rolled at drop**, and a **signature mechanic** (server-side spell/aura script that changes how a class plays, e.g. Purifying Brew heals, finishers refund combo points). Unique tiers I/II/III (D2 normal/exceptional/elite) by source: Superuniques and raid tiers 1–2 → I; raid tiers 3–5 → II; 6–7 → III (more random suffixes, higher fixed tier). Drops from its Superunique (10% +5%/miss) or dungeon/raid boss (**pity ladder 20% +20% per run, guaranteed by run 5**, `character_arpg_pity`). Every boss drops ≥1 item with 3+ affixes; every 3rd kill without a 5-affix item guarantees one. Examples in `docs/BALANCE.md` §8, §13.
- Custom names need custom item entries: test server-sent DB2 `Item-sparse` hotfixes in m2; otherwise client patch.
- **Unique powers** (owner 2026-11-22, numbers in `docs/BALANCE.md` §8b): `arpg_unique_power` (id, name, trigger: chance-on-hit /
  chance-on-heal / when-struck / every-Nth-hit, kind: damage / heal-absorb / flat, school, radius, targets, spell for the log)
  + `arpg_unique_power_tier` (power, tier, chance or N min-max, magnitude min-max, internal cooldown). Scaling stat **Power =
  max(attack power, spell power)**; heal/absorb powers scale on max health. Each Unique item instance stores its power tier
  and both rolled numbers (`item_instance_arpg_unique`). Tooltip line from client patch rows per (power, tier, chance step 1%,
  magnitude step 5%), "- Perfect" when both numbers roll their maximum. Runs on the effect-affix machinery (Loot/AffixEffects).
- **Charms (owner 2026-11-28, change m9-charms):** every character gets one **Charm Pouch** (720000, soul-bag-type container:
  only charms fit, 8 slots); a charm's lines count **only while it sits in the equipped pouch**. Small / Large / Grand Charm
  (720001-3, green/blue/purple) roll 1 / 2 / 3 lines from `arpg_charm_affix` when they reach the bags (flat stats = a share of
  a ring's B at the loot level; magic find, gold find, XP, move speed, armour, elite damage/reduction). Unique charms
  (orange, one each): Heart of the Pandaren (Superuniques, 2%), Goblin's Lucky Coin (Treasure Goblins, 5%), Riftwalker's Sigil
  (rift level 10+, 10%); fixed lines in `arpg_charm_unique`. Drops by monster kind (`Arpg.Charms.Drop*`, sizes 70/25/5).
- **Bag upgrades (owner 2026-12-09, change m23-bag-upgrades; replaces "only charms fit, 8 slots"):** the Charm Pouch is a
  normal bag; only its first N slots are **charm slots** (gold tint + star in Bagnon / default bags, ArpgUI `BagSlots.lua`).
  Charms anywhere else are inert, and charms may be looted into any slot; a freshly picked-up charm moves into a free charm
  slot at the next charm scan. Pouch tiers 16/22/28/33/36 slots with 8/9/10/11/12 charm slots, upgrade steps 60/150/350/750
  Salvaged Essence. **Essence Bags** (normal bags): buy 20 slots for 25, then 24/28/32/36 for 50/100/200/400. Upgrades keep
  the contents; each character pays its own, no level gate. 36 = the client's bag cap. Numbers in `arpg_bag_tier`
  (generator `sql/tools/gen_bag_tiers.py`); companion menu "Bags"; `.arpg charm bags`.

- **26 gear Uniques (m52, owner 2026-12-26):** 7-26 cover every armour slot, a shield and 10 weapon types (list: change `m52-unique-batch`).
  Extra triggers: spell cast (one roll per finished harmful cast), block, kill, potion, a dodged marked ground skill, killing blow.
  **Class rule:** monsters, bosses and crafting only give a class a Unique it can use (`arpg_unique_rule`: weapon and class masks); body
  armour Uniques come in the class's armour type. Trinkets carry no affixes, so no trinket Uniques.

### 4.5 Paragon (m4)
- From 90, XP goes to `character_paragon`. XP for next level = `Base × Growth^level` (config).
  **Target: ≥ 5 levels per 2-hour session at the start**, low Growth so it slows gradually.
- 1 point/level in 4 tabs: Core (strength, agility, intellect or stamina - **any of them, no main-stat guess**, owner 2026-11-22), Offense (crit, haste, mastery), Defense (armour, dodge/parry, avoidance),
  Utility (move speed cap +10%, magic find cap +100%, gold find). Applied via stat modifiers on login/spend. Free respec at NPC (optional gold cost).
- ArpgUI draws the Paragon bar + panel (client has no XP bar at 90); `.paragon` commands as fallback.
- **Decided (owner 2026-11-22):** Diablo 3 rotation (each level's point goes to the next tab, Core -> Offense -> Defense ->
  Utility; the player picks the stat inside the tab), **free respec**, quests at 90 give **full** Paragon XP.

### 4.6 Dungeon scaling (m5)
- On entering a 5-player instance: N = party members incl. bots (1–5) → multipliers, then `Arpg.Dungeon.Difficulty` (1.0).
  Creature level follows the party leader. Boss mechanics unchanged. Built on the core's AutoBalance (instance scaling, already ported).
- Solo roles: `Arpg.Dungeon.SoloNonTankDamage` (0.75, extra creature-damage multiplier when the lone player isn't a tank spec) and `Arpg.Dungeon.SoloTankDamageDealt` (1.25), so both a Brewmaster and a Rogue can solo (analysis: `docs/BALANCE.md` §5).
- **Healers solo too:** `Arpg.Dungeon.SoloHealerDamageDealt` (1.6) + healing-to-damage affixes (Radiant, Zealous, of Atonement, of Martyrdom) and healer Uniques (`docs/BALANCE.md` §10).
- **Low-level bosses (m42, owner 2026-12-23):** 5-man bosses of original level up to 60 use three Superunique skills in turn, one per
  instance every 8-12 s: quick (interruptible, 30% of maximum health), slow (not interruptible, 60% of current health, never kills), a
  Lob (5% per second in the pool); off while a bot is in the dungeon. They swing with a damage multiplier of at least 6. Scaled
  creatures' spells get the level step once (`Arpg.BossSkill.*`, `Arpg.Dungeon.BossMinDamage`, `Arpg.Dungeon.SpellLevelOnce`; BALANCE §20).
- **Dungeon level selector:** the player picks the level a dungeon runs at (dungeon min level … own level; ArpgUI Difficulty panel row "Dungeon level" = every dungeon (m39, owner 2026-12-17; `.difficulty dungeonlevel N`), or per dungeon `.arpg dungeon level <char> <map> <n>`, which wins; remembered); creatures and loot (B, affix tiers) follow the chosen level. The dungeon slider (m39) adds its levels on top, and a raised level always rescales (AutoBalance's skip range ignored).
- **Paragon raises raid loot tier:** Ascended affix tiers T6/T7/T8 (110/120/130% of T5) need raid tier 3/5/7 **and** Paragon 25/60/110 (`docs/BALANCE.md` §12).
- **Raids are the endgame tier** (owner 2026-11-22): every raid scales to the leader's level, then party size (solo: 10% health, 25% damage of 10-man normal), then a per-raid tier multiplier `1 + 0.15 × tier` from `arpg_raid_tier` (tiers 1–7: Classic → Siege of Orgrimmar, with recommended Paragon). Paragon power is how you climb tiers; loot affixes roll for your level so old raids stay useful. Details: `docs/BALANCE.md` §6.

- **The Gauntlet (owner 2027-01-01, change m83-gauntlet):** "an alternative to leveling", cramped on purpose. Companion menu /
  `.gauntlet enter|new|leave` (level 10+): own instance of Ragefire Chasm without stock monsters, 10 different Superuniques
  (`arpg_gauntlet_spot`) from zones within 2 levels, one at a time, 10 s apart; open-world strength (no solo-dungeon numbers, no
  zone cap), dungeon difficulty slider, party-size health. Death: revived at the entrance after 8 s, opponent healed. XP of the
  kills capped at 50% of a level per run, finishing lifts a run to 10% ("so it's a grind fest"). Last one: + a purple, a second
  Unique roll. 15 ore / herb nodes of the character's level, each chamber's after its kill. Unfinished runs stay open 60 min;
  leaving returns to where one entered from. `Arpg.Gauntlet.*`.
- **Rifts (owner 2026-11-28, change m9-rifts):** timed, levelled runs of any 5-man dungeon. Key per character (starts 1);
  open a level 1..key at the companion ("Open a Rift") or `.rift open <n>` (old instances reset); the next 5-man dungeon is
  the rift. Monsters x `Arpg.Rift.HealthGrowth`^level (1.10) health, x `DamageGrowth`^level (1.07) damage on top of party
  scaling; from level 2 Fortified (trash +20%/+30%) or Tyrannical (bosses +30%/+15%). Par per dungeon (`arpg_rift_dungeon`,
  default 25 min), +10 s per death, chat at 50/75/90%. The final boss (`instance_encounters.lastEncounterDungeon`) ends it:
  key +3 (<= 60% of par), +2 (<= 80%), +1 (in time), 0 (late); best level kept. Rewards: 2 + level/3 gear items (max 8,
  boss-loot rolls, epic 10% + 3%/level), gold, Paragon XP at 90, charm 20% + 2%/level, Riftwalker's Sigil from level 10;
  late runs half, no charms.

| Party size | Health | Damage |
| --- | --- | --- |
| 1 | 30% | 40% |
| 2 | 45% | 55% |
| 3 | 65% | 70% |
| 4 | 80% | 85% |
| 5 | 100% | 100% |

### 4.7 Loot pet and loot filter (m2b)
- Pet: non-combat follower (existing model), `.arpg lootpet on|off`, persists, re-summons after zoning/death. Queues the player's
  kills, plus (every 2 s) any corpse within `Arpg.LootPet.ScanRadius` (40 yd) the player may loot - demon/party kills (m2d); out of combat (`Arpg.LootPet.WaitForCombatEnd`) walks to each corpse, digs, transfers loot (gold at once, quest items always,
  overflow mailed). Unreachable after `Arpg.LootPet.ReachTimeout` (3 s) → loot from where it is. Only items with loot rights;
  group-roll items stay in the roll. Builds on MoP's native area looting.
- Filter (server-side, applies to pet and manual looting): ordered rules per character (`character_arpg_lootfilter`) matching
  quality, "not usable by my class", item class/subclass, affix count, best tier, ilvl vs equipped, item ID lists.
  Actions: Pick up / Leave / Auto-sell (vendor price as gold) / Dismantle (Salvaged Essence by the companion's Salvage rules; items that can't be
  dismantled go on to the next rule, m48) / Highlight (beam on corpse). Quest items, Uniques, gold always kept.
  ArpgUI panel + `.arpg filter` commands. "Copy from..." (m62) replaces the rules with another character's: the account's characters in a list,
  any other by name (`.lootfilter sources` / `copy <name>`).
- **Away while flying (m47-flying-pets, owner 2026-12-25):** on a flying mount, in flight form or on a taxi the companion and a warlock's Wild Imps are put away and come back on landing; a ground mount leaves them out.
- **Companion roles** (owner request 2026-11-22): the loot pet is a multi-role companion. One creature template carries native
  NPC flags, so right-click opens the game's own windows - no new UI: **vendor** (sell; buys reagents from `arpg_companion_vendor`),
  **repair**, **bank**, **mailbox**, **reforge**, **transmogrification** (appearance changer) and **void storage**. Each role is a
  config switch (`Arpg.Companion.Vendor`, `.Repair`, `.Bank`, `.Mail`, `.Reforge`, `.Transmog`, `.VoidStorage`; all 1).
  A gossip menu offers **appearance**: pick the companion's model from `arpg_companion_model` (unlocked list; `.arpg companion model`).
  Roles never work in combat or in instances' boss areas (`Arpg.Companion.InCombat` 0). Later roles (not v1): gathering herbs/ore,
  stable master, a "stash" shared between characters.
- *Implemented 2026-11-23 (m2b):* filter rules in text form (`quality<=0 usable=0 affixes>=3 tier>=5 vs=0 class=4 ids=1,2 ->
  sell|leave|pickup|highlight`), applied when a corpse/chest's loot is rolled (sell = gold at once; v1 leave = out of the loot);
  loot companion = creature 1000001 (follow, queue, walk to corpse, 3 s reach timeout, walks back beside the player after the last corpse (m2c), core loot store path, mail on full bags,
  9 looks); roles via gossip menu (Sell and repair, Bank, Mailbox open the native windows; reforge/transmog/void flags set,
  in-game check pending); ArpgUI L button + filter panel over `.lootpet` / `.lootfilter` player commands.

- **Class trainer on the companion (m9-stacks-trainer):** reset specialization/talents, Dual Specialization
  (`Arpg.Companion.DualSpecCost`, 0 since 2026-11-28), Proving Grounds at 90, learn a new profession. (MoP class spells come at level-up.)
  Resets are free and unlimited (`Arpg.Companion.FreeRespec`, owner: "full freedom to play around with builds").
- **Auction tooltips:** the auction list packet has no affix enchant slots; ArpgUI asks `.ahinfo data` and adds the lines.
- **Big stacks (m9-stacks-trainer, owner 2026-11-28):** every stackable item stacks to `Arpg.Stacks.Max` = 999 (server in
  memory + Item-sparse hotfix rows for the client). Camera: ArpgUI raises the max zoom distance (~2x, `/arpgcam`).

- **Companion professions (m10-companion-professions, owner 2026-11-28):** companion "Professions" -> per known profession a
  trainer window with every rank and recipe of all its trainers, and "Reputation recipes for gold" pages (rep / token / daily
  recipes as copies without reputation; `arpg_recipe_price`: 25 / 75 / 150 / 300 / 600 g by required skill <=300/375/450/525/600, epic x2).

- **Loot filter gear rules + builder (owner 2026-11-28):** rule condition `gear=1/0` (weapons+armour / everything else); quick buttons sell only grey/white **gear**; ArpgUI "New rule..." window (`/lootrule`, LootFilterBuilder.lua) builds rules from cycle buttons.

- **Enhancement weapon scaling (m49, owner 2026-12-25):** Mental Quickness (spell power = 65% of attack power) follows the final weapon damage of both hands
  (Cruel included) against the normal weapon of the level; strength / floor / cap in `Arpg.Shaman.Weapon*`. A normal weapon = stock, a weaker one too (never below stock; Cruel always adds).
- **Enhancement with a shield (m50, owner 2026-12-25):** close to dual wield: Lava Lash bonuses / spread from the main hand, Flametongue on the shield (+7% magic, a block burns the attacker; casting it anyway works and shows a notice, 2026-12-27),
  Maelstrom procs x1.8, shields roll their own Cruel (m69, owner 2026-12-28: the main weapon's no longer counts twice). All in `Arpg.Shaman.Shield*`. Several Cruel lines multiply.
- **Rogue with a shield (m78, owner 2026-12-31):** the main weapon stands in for the off hand at off-hand damage: Mutilate / Killing Spree second hits, Shiv (client patch), and half of the landed
  auto attacks add a "shield strike" at half damage (poisons, Combat Potency, Shadow Blades). Estimated 93-97% of dual wield. `Arpg.Rogue.Shield*`.

### 4.8 All professions (m1b)
- Primary-profession limit 2 → 11: `MaxPrimaryTradeSkill = 11` (config, no core patch; set by `write-confs.ps1`). ArpgUI professions panel
  (spellbook only shows 2 primaries).
- **The crafting wheel** (owner 2026-11-22): quest and farm → bags full of materials and drops → back in town: craft, sell, filter,
  keep the good rolls → out again. Crafting is a real source of chase items, not a side activity:
  - **Crafted gear rolls affixes** (already live: crafting is an item source; values follow the crafter's loot level).
  - **Skill matters:** recipe colour sets the roll: orange/yellow recipes +1 affix tier, and a crafter at the profession's max skill
    rolls one extra affix (within the quality's limits). Grey recipes roll at T1 (no exploit by spamming trivial recipes).
    *Implemented 2026-11-22:* colour thresholds as the client (yellow = SkillLineAbility min, green = (min+max)/2, grey = max);
    "max skill" = `Arpg.Craft.MaxSkill` (600); the extra affix never goes past the quality's max count (a green at max skill
    always rolls 2). Unique ladder per character and profession in `character_arpg_craft_pity` (`Core/Craft`, `Loot/Crafting`).
  - **Crafted Uniques:** each craft of a green/blue/epic item has a `Arpg.Craft.UniqueChance` (2%) chance to become a **Unique of
    the same slot and armour type** (BALANCE §8b powers, tier from the loot level), with a per-character, per-profession pity
    (+1% per craft without one, `character_arpg_pity`). Orange/yellow recipes only.
  - **Catalysts:** Champion and Superunique kills drop **ARPG catalysts** (one item type per tier band); using one in a craft
    raises the roll by +1 tier and doubles the Unique chance for that craft. Champions finally feed the crafting loop.
  - **Salvage:** unwanted affixed items break down (at a vendor or the companion) into **essences** per affix count; essences buy
    catalysts and later the Mystic's rerolls (gold and material sink, BALANCE §7).
  - Loot filter and companion (m2b) do the sorting: auto-sell below a rarity, keep by affix/tier rules.
  - Tests: forced craft of a known recipe for the test character (`.arpg test craft <char> <spellId> [catalyst]`) → affix
    count/tier rules, Unique pity forced to fire, catalyst +1 tier; no rate tests (TESTING §3c).

- *Implemented 2026-11-26 (change `m6-custom-items`):* custom items 700001-700003 (Lesser/Greater/Grand Catalyst), 700010
  (Salvaged Essence) via `item_template` + `hotfix_data` (no client patch). Champion leaders (25%) and Superuniques (100%) drop a
  catalyst of their band (by the monster level's affix tier); a craft that rolls affixes uses up the lowest fitting one (+1 tier,
  x2 Unique chance). Companion dialogue: Salvage (affixed greens/blues in the bags, confirm; 1 essence per affix, Uniques kept
  unless `Arpg.Salvage.IncludeUniques`) and Buy catalysts (30/90/270 essences; blank bases 15/45/135 - tripled 2026-11-30, change `m11b-exchange-costs`). Break down catalysts (`m67`): 1 Greater -> 3 Lesser, 1 Grand -> 3 Greater. All numbers in `Arpg.Catalyst.*` / `Arpg.Salvage.*`.

- **Quest essence (owner 2026-12-29, change `m70-quest-essence`):** every quest handed in gives 10 Salvaged Essence
  (`Arpg.Quest.Essence`); dailies / weeklies always, other repeatables once a day each (`EssenceRepeatDaily`); quests done before
  are paid once at the character's next login (`EssenceBackPay`).
- **Starting reputation (owner 2026-12-28, change `m68-start-reputation`):** Mag'har and Kurenai are raised from Unfriendly to Neutral at a
  player's login (`Arpg.Reputation.StartNeutral`).
- **Workbench, Imbue, catalysts by choice (owner 2026-11-30, change `m11-crafting`):** normal recipes no longer use a
  catalyst from the bags (`Arpg.Catalyst.AutoUse` 0). **Workbench** (companion > Professions > <profession> > Workbench, ArpgUI
  window): the profession's blank bases at the character's 10-level bracket; skill gate per bracket (1/50/125/175/225/300/
  350/425/525); costs = the bracket's material (bars / leather / cloth / inks / dusts) x6 green, x18 + a catalyst blue,
  x8 (at 60) .. x15 (at 90) x6 + a Grand Catalyst epic (epic from 60), plus gold (`Arpg.Workbench.*`); the blank rolls the
  most affixes for its quality. **m11c (owner 2026-12-01):** any bracket 10-90 from a selector (skill gate applies; above
  your level = not wearable yet), skill-ups like a recipe of the bracket's colour (orange/yellow/green/grey from the
  bracket's need to the next one's), blue 3 catalysts of its band / epic 5 Grand, plus Salvaged Essence per 10 bracket
  levels (green 0, blue 5 -> 10 at 20 / 45 at 90, epic 15); blanks disenchant (core DisenchantID from client data).
  **Imbue** (companion > Professions > Enchanting > Imbue, ArpgUI window): on an affixed bag
  item (not equipped, not a Unique) reroll a line (Enchanting 150, 5 essences + Lesser), raise a line one tier up to the
  level's cap (300, Greater) or add a chosen affix to a free line at the level's top tier (450, Grand); the other lines keep
  their values (`Arpg.Imbue.*`). **Exotics (owner 2026-12-10, change `m24-exotic-crafting`):** the Workbench of Jewelcrafting cuts exotic proc gems (prismatic, Unique-Equipped per effect, gem rolls kept per item) and Enchanting puts an exotic proc straight on a worn item (weapon: hit/spell/DoT procs; off-hand and shield: when-struck; gloves and bracers: heal procs). Cost 40 of the bracket's family material + bracket x 500 x 5 copper (`Arpg.Workbench.Exotic*`); the bracket gives the proc rank. **Supplies:** the companion's profession menu sells the reagents base vendors sell.

- *Mounts in combat (owner 2027-01-01, m82):* ground and flying mounts can be summoned in combat in the open world, ground-only ones in dungeons and raids too, none in battlegrounds; a direct hit or moving cancels the cast (`Arpg.Mount.InCombat`, `InCombatDungeon`).
- *Mount shop (owner 2026-11-26, change `m2b-mount-shop`):* the companion's dialogue sells the 64 reputation mounts for gold
  (`Arpg.MountShop.Price` 5000, per-row override in `arpg_mount_shop`), no reputation needed. First of the planned gold sinks.

- **Guardrails (m9-stacks-trainer, owner 2026-11-28 "my other professions were wiped"):** the client has only 2 profession
  slots, so its trainer refuses a 3rd new profession and its "abandon" may hit the wrong one. The client's abandon is refused
  (`Arpg.Professions.AllowClientAbandon` 0; `.professions abandon <name>` instead); every profession learned/removed is logged
  ("[ARPG] <char> profession ..." in Server.log); the companion's "Class trainer" page teaches the Apprentice rank of any
  missing profession. Higher ranks and recipes come from the normal profession trainers (they check the skill only).

- **Gathering nodes (owner 2026-11-28 "respawn VERY fast"):** herbs, ore veins and fishing pools respawn after 30 s (`arpg_node_respawn.seconds`, server start; stock timers in `arpg_node_respawn_stock`). Pools unchanged.

- **No tools (m75, owner 2026-12-30):** recipes of the six crafting professions need no hammer, rod, kit, inking set, ... in the
  bags (`Arpg.Profession.NoToolSkills`, client patch `SpellTotems.dbc`; the server never checks tools). Workstations are still needed.
- **Less profession grind (owner 2026-11-28):** herbs / ore / skinning / fishing at any skill (`Arpg.Gather.AnySkill`; below the requirement: catch-up - the loot of the best node your skill allows, leather of your skinning bracket; fishing pools no catch; the skill-up always; hook `ArpgHooks::GatherUnderskilled` + client patch Lock.dbc requirement 0); trade goods in loot x2-4 per stack (`Arpg.Loot.MaterialMultMin/Max`); crafting skill-ups 5 points (`SkillGain.Crafting`), recipes yellow +25 / grey +50 later (`Arpg.Craft.YellowExtend/GreyExtend`, hook `ArpgHooks::CraftSkillRange`). Disenchanting at any Enchanting skill (m25, owner 2026-12-10, `Arpg.Disenchant.AnySkill`): below
  the item's requirement you get the best disenchant loot your skill allows (same class, quality, else lower); every disenchant is
  an orange skill-up (`Arpg.Disenchant.AlwaysSkillUp`); hooks `GatherUnderskilled` (Spell::CheckItems) + `DisenchantLootId`.
- **Item locks (m26, owner 2026-12-10):** the ArpgLock addon locks / unlocks the item under the mouse (key binding, Alt+Right-click,
  `/lock`); a locked item can be equipped, socketed, enchanted and imbued but not sold, destroyed, disenchanted, salvaged, mailed,
  auctioned or traded (`Arpg.ItemLock.Enabled`; hook `ArpgHooks::ItemLocked`). Chosen over lock slots in the Charm Pouch.
- **Nodes, leather and cloth of your level (m63, owner 2026-12-27):** where a zone is upscaled, herb and ore spots turn into nodes of the highest
  real player near (150 yd), up to the zone's cap (`arpg_level_node`); leather and cloth follow the scaled monster's level
  (`arpg_level_material`). 20% keep the zone's own (`Arpg.Nodes.LevelUp` / `KeepPct` / `Materials`).
- **Next tier from gathering (m10b, owner 2026-12-01):** a gather / skin loot holding a material also gets 1-4
  (`Arpg.Gather.NextTierMin/Max`) of the NEXT tier's material once the character reaches that tier's level
  (`arpg_gather_next_tier`: copper -> tin from 20, light -> medium leather from 20, herbs band to band ... ghost iron /
  exotic leather / green tea leaf); only one tier up, so moving on still pays.

### 4.9 Character creation (m6)
- Any race with any class (e.g. Undead Monk): server SQL (playercreateinfo, spells, skills) + client `CharBaseInfo` patch.
- *Implemented 2026-11-23:* `sql/tools/gen_any_race_class.py` adds the 43 missing pairs (165 total): start at the race's own start
  (Death Knights: shared DK start), class action bar and start items from a reference race of the same faction family, level stats =
  reference race's class stats + (race warrior - reference warrior) per level, race masks ORed into class skill/spell rows.
  Client: `build-client-patch.py` packs `CharBaseInfo.dbc` (all 165 pairs) into the patch MPQ and copies it to the server DBC folder.
  Check: `arpg/scripts/test-char-create.ps1` (headless create of an Undead Monk, DB check, erase).
- **Any weapon** (owner 2026-11-26, change `m6-any-weapon`): any class can equip any weapon type and a shield. Every real
  player gets every weapon proficiency + Shield (spell for the client, skill at the level max for the server's equip check)
  at login and on level change. `Arpg.AnyWeapon.Enabled` (1), `.Bots` (0: bots keep their class's weapons), `.DualWield`
  (0). Not covered: items limited to a class by the item itself (`AllowableClass`).
- **Shield Guard** (owner 2026-12-23, change `m40-shield-guard`): any non-tank spec with a shield equipped blocks 25% of melee hits
  (30% each, also while casting), takes no critical hits from monsters and 10% less magic damage from them - everywhere, real
  players only. Tanks get the no-crit and magic parts too, with the core's own block: Protection with a shield; Blood, Guardian,
  Brewmaster and Dark Apotheosis warlocks without one (`Arpg.Shield.Tanks`). `Arpg.Shield.*`; test: `.arpg test shield`.
- **Class abilities with any weapon** (owner 2026-11-27, change `m6-any-weapon-skills`): no class ability needs a specific
  weapon type or a one-hand/two-hand/off-hand weapon. Class spells whose requirement includes a melee weapon accept any melee
  weapon in any hand (35 spells: Backstab, Mutilate, Dispatch, poisons, Shiv, Envenom, Blade Flurry, Seasoned Soldier,
  Single-Minded Fury, Titan's Grip, Might of the Frozen Wastes, Way of the Monk, ...); Mutilate, Lava Lash and Wild Strike
  (`Arpg.AnyWeapon.MainHandSpells`) need no off-hand weapon and hit with the main hand. **Kept:** shield requirements (Shield
  Slam, ...), Hunter shots (a bow, gun or crossbow), armour specialisations, script damage bonuses (Ambush/Hemorrhage with a
  dagger, Heroic Strike with a one-hander). Server: `Arpg.AnyWeapon.Skills` (1, all characters incl. bots); client: same
  edits in the patch MPQ (`SpellEquippedItems.dbc`, `SpellMisc.dbc`).
- **Starting quests for new pairs** (owner 2026-11-27, change `m6-start-quests`): starting zones gate their chain behind class
  quests (Shadowglen: sigil -> class trainer -> "Priestess of the Moon"; Northshire splits every step by class). A new pair
  borrows the Warrior's class quests of its starting zone (`arpg_quest_proxy`, `sql/tools/gen_start_quests.py`); steps at a
  class trainer complete on accept. `Arpg.StartQuests.Enabled` (1). Not covered: Death Knight start, level 10+ class quests.
- **Death Knights from level 1 (m15, owner 2026-12-01):** level 1 (`StartHeroicPlayerLevel` 1, no level-55 character
  needed, up to 10 per realm); start: Horde races Deathknell (the Undead chain), Alliance races Coldridge Valley (Dun
  Morogh), Pandaren the Wandering Isle (the Warrior's start: "Much to Learn", Trainee's Sword won back in "The Lesson of the Iron Bough"; m15b). Class-only steps: Deathknell's Warrior steps count as done once "Scourge on our
  Perimeter" is turned in and "Novice Elreth" goes into the log (`arpg_dk_quest_skip`); Coldridge (side branch) and the
  Wandering Isle (class-free versions) need nothing. Spells: `arpg_dk_spell_level` (gen_dk_spell_levels.py; kit over 1-8,
  specialization at 10, the rest 12-78 in order, 80+ unchanged; client SpellLevels.dbc in the patch). Talents 15/30/45/
  60/75/90 (ArpgUI DeathKnight.lua fixes the client window). Mail until 40, plate from 40 (blanks too). A spell known before its level is unlearned with its aura at login / level change (the core casts Frost Presence on every new DK; m14b). The race's Warrior outfit
  (server at creation + client preview). `Arpg.DeathKnight.LevelOne` (1). Check: `arpg\scripts\test-dk.ps1`.

### 4.10 Bots (m7, last)
- *Implemented 2026-11-26:* 500 random bots (write-confs default). Dungeon Finder any level = upstream's switches, set by
  write-confs: `LFG.AnyLevel.Enable/Random/Scenarios` = 1, `AiPlayerbot.LfgAnyLevel.Enable` = 1, `.LevelWindow` = 3 (no code of
  ours; out-of-range dungeons scale through AutoBalance + our m5 hook). Raid Finder stays off (raids are entered solo, m5).
- *Bot crowding (2026-11-26):* upstream's dynamic level brackets (`AiPlayerbot.LevelBrackets.*` via write-confs, real-player
  weight 10, factions synced) put many more random bots at the real player's level; they quest and grind in that level's zones.
- *Bots understand affixes (2026-11-26, v1):* playerbots `StatsWeightCalculator` got one hook (`ExtraItemStats`, // ARPG:);
  mod_arpg adds the affix stats of the item a party bot (a bot in a real player's group) owns, weighted by the bot's spec, so
  it equips the better roll. `Arpg.Bots.AffixScoring` (1). When anyone joins a group that has a real player, each bot's
  equipped greens-epics without affixes roll once, `Arpg.Bots.PartyAffixTierOffset` (-1) tiers from the player's
  (`Arpg.Bots.PartyGear` 1). Not yet: corpse loot (Need rolls) scored by planned affixes.
- Enable playerbots (300 → 1000). Verify: scaling bot-lock, party-size scaling with bots, bot loot rule.
- Dungeon Finder hook: real player queuing → any dungeon at any level; bots matched to player level ±`Arpg.LFG.BotLevelWindow` (3).
- Optional: bot crowding (idle bots of the zone's level range move to the player's zone).
- **Bots understand affixes** (owner 2026-11-22): playerbots scores items from the template only
  (`mod_playerbots/src/Mgr/Item/StatsCollector::CollectItemStats(ItemTemplate const*)`, used by `StatsWeightCalculator`
  and `BotFactory::InitEquipment`). Add an instance-aware score = template + mod_arpg `ItemStatLines(itemGuid)` with the same
  spec weights, so bots equip better rolls and roll Need sensibly. Bots in the real player's party (and companions) get affixed
  auto-gear (`Arpg.Bots.PartyAffixTierOffset`, default -1 tier); random world bots stay vanilla (DB and CPU stay lean).
- **Living auction house** (owner 2026-11-22): bots only *visit* auctioneers today (town errands); the core's AuctionHouseBot is
  off and lists/buys by template only (no affixes - no player pickup). Plan: (1) AHBot seller on for profession materials;
  (2) a share of AHBot gear listings rolls affixes (moderate tiers), priced by the sell formula × `Arpg.AH.AffixMarkup`;
  (3) AHBot buyer values affixes (count × tier), so a good roll sells better there than at a vendor.
- Idea (owner to decide): crafter at max skill → +1 affix tier on crafted items (crafting already rolls affixes).

### 4.11 Playing with friends (m8, owner 2026-11-27)
- Mates connect over **Tailscale** (private network; no port forwarding). Servers bind per `network.local.ps1` (`write-confs
  -BindIP`); the realm address is the owner's Tailscale address (`set-realm-address.ps1`), loopback for the owner's own client.
- **Sign-up page** (`arpg/signup/signup.py`, port 8090): name + password twice -> a normal player account (never GM, never over
  an existing account); invite code, account cap, rate limit; settings in `signup.local.json`. Test: `test-signup.ps1`.
- **Client kit + updater** (owner 2026-12-22): the kit (`make-client-kit.ps1`, on the sign-up page) installs a small updater; it fetches
  the patch, all Arpg* addons and the exe from the sign-up web server and starts the game. The owner's other addons are optional
  packs a mate ticks in a checklist (`addon-packs.json`). The owner publishes by hand
  (`publish-client.ps1`). Mates bring their own 5.4.8 client. Test: `test-client-updater.ps1`.
- **Backups:** auth + characters before every rebuild (`backup-db.ps1`, last 30); rebuild-and-test won't restart while a real
  player is online. Guide: `docs/FRIENDS.md`.
- **Rules with several real players** (owner 2026-11-27, "as recommended"): a monster scales to the highest level among the real
  players near it; the Vale world tier follows `Arpg.Paragon.WorldTierMode` (highest, change any time: average | lowest).
  **Personal loot** (`Arpg.Party.PersonalLoot`): the killer keeps the corpse (round robin; groups with 2+ real players switch to
  it), every other real player of the group within `PersonalLootRange` (100 yd) gets their own roll of the loot table + their own
  Champion/Superunique/boss extras and Unique counters, straight into the bags (mailed when full). One companion per player.
  Bots with friends: `$FriendsBotCount` (300) in network.local.ps1.

### 4.12 Vows (m17, owner 2026-12-03)
Selectable play-style powers with a price, sworn at the companion: one boon (a mechanic or a big bonus) and one malus each.
Any class may take any Vow; first slot at level 20, second at 80 (same pool); switching free out of combat, cooldown
`Arpg.Vow.SwitchCooldown` (0 while testing). First build: Battle Caster (swing while casting, -20% spell power/healing), Glass Cannon, Juggernaut, Reaver
(weapon splash), Volley (ranged chain), Gunslinger (ranged-weapon abilities with a melee weapon), Bloodbound (10% life leech, heals from others -30%), Tumbler (Dodge Roll + speed),
Warden (stun skill + longer CC). Monster rebalance afterwards (m18-balance).
Catalogue and numbers: `openspec/changes/m17-vows/proposal.md`; tuning later through monster numbers.

### 4.14 In-game guide (m51, owner 2026-12-26)
Client addon `ArpgGuide` (`/guide`, "?" button): searchable catalogue of starter tips and our changes, links and window buttons. Text in `Pages.lua`.

### 4.13 Sunsong Ranch farm (q5, owner 2026-12-09)
Each character has their own farm at Sunsong Ranch (16 plots in blocks of 4, unlocked through the Tillers): till, plant seeds,
fix problems (water, bug spray, kill the pest, pull weeds...), harvest produce + quest credit. Grow time `Arpg.Farm.GrowMinutes`
(owner: 10 minutes). Design: `openspec/changes/q5-sunsong-farm/design.md`.

## 5. Client patch pipeline (m2 spike, m6 full)
- Git tracks only sources: `arpg/client-patch/dbc/*.csv` (rows we add/override, reserved high ID range), `icons/`, `arpg/addons/ArpgUI/`.
- Build: merge CSV rows into the extracted base DBC/DB2 → **copy the same files to the server's DBC dir** → pack MPQ
  (Ladik's MPQ Editor CLI) with a version in the name → deploy to the client `Data\` and delete the client `Cache\`.
- Server tells the addon the expected patch version on login; addon warns if outdated.
- Open question (m2 spike): exact MPQ names/folders the 5.4.8 client loads custom patches from.
  **Spike result (2026-11-22): WORKS** with the unlocked exe **`Wow-64-all.exe`** (wowmodding.net file 367 "WoW MoP 5.4.8
  cracked exe 64-bit", "all" variant; audited: same size/sections/imports as the original, 18 bytes changed in 6 places,
  no new code, Defender clean). It keeps the classic login and loads **plain** files from **`Data\enUS\wow-update-enUS-20000.MPQ`**
  (no patch wrapper, no metadata; numbers above Blizzard's are fine). In game: a changed Blizzard row, a new row 5300 and a
  new row **60000** all show on tooltips → our enchant ids start at 60000. The stock-ish `Wow-64.exe` rejects any
  non-Blizzard archive data (9 rounds, `arpg/client-patch/TEST-SCENARIOS.md`). The desktop shortcut starts `Wow-64-all.exe`.
  **Rule:** rows we add to a client DBC go into the server's DBC dir too (server and client must agree).
  Display: the client never shows enchant slot 8 (MoP reforge) unless the item has a random-suffix id. **Probe 2026-11-22: an
  item with a (custom) random-suffix id shows all five slots 8-12 with our rows' exact values and gets the suffix in its name**
  ("Gloomshroud Armor of the ARPG Probe"). So affixed items get 5 lines + a D2-style name: suffix rows 30000 + affix id in
  ItemRandomSuffix (client patch AND server copy - chat links validate the id), name from the highest-tier affix.
  Tools: `arpg/client-patch/build-probe-patch.py --plain`, StormLib from source (`arpg/tools/bin/StormLib`),
  `.arpg test probeitem <char> <item> [enchant]` (slot 9).

## 6. Workflow
- OpenSpec-style changes in `openspec/changes/<id>/` (proposal, tasks, spec deltas with SHALL + WHEN/THEN); archive into `openspec/specs/` when done.
- Testing: unit tests (pure logic in `mod_arpg/src/Core/`), `.gmtest` over SOAP, `.botscenario` (m7), playtests — see `docs/TESTING.md`.
- Upstream sync every 2–4 weeks with `arpg/scripts/update-upstream.ps1` (stable branch, merge not rebase).

## 7. Later ideas (not scheduled)
- Multiplayer with friends: updater and Tailscale done (4.11);
  group rules (scale to highest-level real player, personal loot, a pet per player, shared Superunique spawns).
- Reforge-style "Mystic" NPC; Challenge-Mode-based keys; loot pet gathering herbs/ore; daily world affixes on Champion packs.
- Isolation from work setup (optional): VS Code "WoW" profile, MySQL on 3307 with manual start, no PATH changes, Git `includeIf` identity.
