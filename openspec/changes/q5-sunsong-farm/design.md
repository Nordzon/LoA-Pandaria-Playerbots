# q5-sunsong-farm - design

## Data found (2026-12-09)
- Plot anchors: 16 x General Purpose Bunny 55626, map 870, area 6039, two blocks of 2 x 4
  (guids 516075/76/89/91-102/111, x -172..-150, y 637..652, z 165.49).
- Plot creatures: Untilled Soil 58562 (spellclick 46598, retail rode a "plow" vehicle - not used), Tilled Soil 58563,
  EZ-Gro tutorial set 59985 Untilled / 59990 Tilled / 59991 Growing / 59987 Parched / 59833 Ripe EZ-Gro Green Cabbage,
  Occupied Soil 60172. Per crop: Growing / Ripe / Plump / Bursting / Parched / Infested / Wiggling / Alluring / Smothered /
  Wild / Runty / Tangled <crop> (e.g. Green Cabbage 58566 / 58567 / 60113 / 63157 / 58565 / 60026 / 60029 / 60070 / 60181 /
  60207 / 60218 / 60270).
- Spells (all SCRIPT_EFFECT on the target unless noted):
  - Till Soil 111003 / 115344 (EZ-Gro).
  - Plant <crop> (seed items): 111102 Green Cabbage, 123361 Carrot, 123388 Scallion, 123485 Pumpkin, 123535 Leek,
    123565 Pink Turnip, 123568 White Turnip, 129974 Witchberry, 129976 Jade Squash, 129978 Striped Melon, 115347 EZ-Gro.
  - Harvest <crop> / Harvest Plump <crop>: script effect + KILL_CREDIT "Harvest <crop> Credit" + produce loot (effect 59) +
    Work Order quest start (effect 150), e.g. 111123 / 123355 Green Cabbage. The core already does all but the script part.
  - Fix tools: Rusty Watering Can (item 79104, spell 111108, dummy, cone 5 yd) for Parched, Vintage Bug Sprayer (80513,
    115481, dummy) for Infested; Dented Shovel (89880, 131187 Clear Crop) removes a crop.
  - Plot harvest cooldown auras 115641... (Player Farm - Plot N Harvest Cooldown) - not needed, our state table has the time.
- Quests: Learn and Grow I-V (30535, 30254-30257; II wants 59985/59990 x2, III 59987 x2, IV item 80314 x2), crop quests
  31669-31675 / 31941-31943 (plant credit x1), votes 31945-31949 / 30527 (harvest + plant credit + produce), Work Orders
  32642-32945 (I: plant credit x8, II: harvest credit x8 + produce x40), Weed War 30052 (57358 x100), Weed War II 30321
  (59524 x100), A Second Hand 30534 (59674).

## Crop states and fixes (from the client spell data, 2026-12-09; Wowhead's farm pages are empty)
"Player Farm - Summon <state> <crop>" spells (110962...130053) give every crop x state -> creature entry; the generator reads
them from Spell.dbc / SpellEffect.dbc (effect 28 misc = entry) so `arpg_farm_crop` is not typed by hand.
| State | Retail mechanic (spell names) | Here |
| --- | --- | --- |
| Parched | Parched aura 115824; Rusty Watering Can 111108 | water it -> Ripe |
| Infested | Infested! 115483; Vintage Bug Sprayer 115481 | spray it -> Ripe |
| Wiggling | Grab Wiggling Crop 115503 -> summons Voracious Virmen 60039 | click -> a virmen jumps out; kill it -> Ripe |
| Alluring | Guard Alluring Crop 115591 -> Swooping Plainshawk 60072 | click -> a hawk swoops in; kill it -> Ripe |
| Smothered | Encroaching Weed 60185 (Pulled 115992) | 1-3 weeds next to it; pull (click) all -> Ripe |
| Wild | "Wild" AoE 137750-137753, Wild Crop Dominated 116109 | click -> the crop fights back; defeat it -> Ripe |
| Tangled | Tangled aura 116233 | click to pull the vines (channel) -> Ripe |
| Runty | Runty aura 116117 | no fix; harvest gives less |
| Plump / Bursting | Harvest Plump <crop> spells | harvest gives more (Bursting: most) |
| Occupied Soil 60172 | Squatting Virmen 60174 | an untilled plot can be occupied: kill the virmen first |
Plot unlocks: spells "Player Farm - Plots 1-4 / 5-8 / 9-12 / 13-16" and "Growing the Farm" (remove the weeds / wagon / stone
that covers a plot): plots come in blocks of 4, each new block covered by debris that is cleared once. Which Tillers step opens
each block is not in any readable source: `arpg_farm_unlock` rows (quest or Tillers reputation rank -> block) with a default of
4 at Learn and Grow V (30257), +4 at Tillers Friendly / Honored / Revered; to verify in game.
Grow time: owner 2026-12-09 "10 minutes" -> `Arpg.Farm.GrowMinutes = 10`.

## Model
- `Core/Farm.{h,cpp}` (no game headers, unit tested): plot state enum, `Advance(plot, now, rules, rng)` (growing -> ripe /
  plump / problem after the grow time), `Fix(plot, tool)`, `Harvest(plot)` -> yield, `PlotsUnlocked(completedQuests, table)`.
- `World/Farm.{h,cpp}`: tables, summons, spell scripts, hooks.
  - `characters.character_arpg_farm_plot` (guid, plot 0-15, state, crop, planted_at; problem/plump are states): saved on every change.
  - `world.arpg_farm_crop` (crop_id, seed_spell, plant_credit, growing/ripe/plump + 8 problem entries, harvest spells),
    `world.arpg_farm_plot_pos` (plot, x, y, z, o - copied from the 16 anchors), `world.arpg_farm_unlock` (quest -> plots).
  - Entering area 6039 (update-area hook): summon the character's unlocked plots (creature per state) at the anchors;
    leaving or logging out: despawn them. Growth is evaluated when the plots are summoned and every N seconds while there.
  - Spell scripts on the plant / till / harvest / tool spells (`spell_script_names`): find the plot creature hit, change state,
    resummon, give the plant credit (KilledMonsterCredit).
  - Spellclick on the summoned plot creatures where retail used a click (till: Untilled Soil; pull: Wiggling / Smothered /
    Tangled / Wild; harvest: Ripe / Plump with the harvest spell).
- Config `Arpg.Farm.*`: Enable, GrowMinutes (10), ProblemChancePct, PlumpChancePct, BurstingChancePct, StartPlots, UpdateSeconds.

## GM / tests
- `.arpg farm <char> status | unlock <n> | till <plot> | plant <plot> <crop> | grow <plot|all> | fix <plot> | harvest <plot> | reset`
  (SOAP-safe, explicit character) drives the same code as the spells.
- Unit tests for Core/Farm; GM test `85-farm.gmtest`: unlock, till, plant (credit), grow (ripe / problem), fix, harvest
  (credit + produce), persistence across relog, Work Order objective counts.

## Learn and Grow tutorial (30254-30256)
- Crop 11 "EZ-Gro Green Cabbage" (seed 115347 from item 80302, harvest 115063 -> item 80314): grows in 15 s (`grow_seconds`) and
  always comes up Parched (`grow_state` 8); its own creatures for Growing 59991 / Parched 59987 / Ripe 59833.
- Credits: till -> `Arpg.Farm.TillCredit` 59985 "Soil Tilled"; plant -> 59990 (crop plant_credit); water -> 59987 (the
  creature's own SmartAI on spellclick, needs the watering can 79104 from 30255); harvest -> item 80314 (quest item).
- Plots: `arpg_farm_unlock` kind 2 = 2 plots while 30254 / 30255 / 30256 is in the log (before 30257 opens the farm).
