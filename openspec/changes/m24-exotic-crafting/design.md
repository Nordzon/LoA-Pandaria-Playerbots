# Design - m24-exotic-crafting

## 1. Proc scale (all numbers in SQL `arpg_proc_rank`, `.arpg reload`)
| Rank | Brackets (Workbench) | Affix tier | Chance | Damage % of max(AP, SP) | DoT-tick chance | DoT damage | Heal proc chance |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 10 | T1 | 20-30% | 45-55 | 10-15% | 36-44 | 30-40% |
| 2 | 20-30 | T2 | 30-40% | 63-77 | 15-20% | 50-62 | 40-50% |
| 3 | 40-50 | T3 | 40-50% | 81-99 | 20-25% | 65-79 | 50-60% |
| 4 | 60-70 | T4 | 50-60% | 99-121 | 25-30% | 79-97 | 60-70% |
| 5 | 80 | T5 | 60-70% | 117-143 | 30-35% | 94-114 | 70-80% |
| 6 | 90 | T6-T8 (Ascended) | 70-80% | 135-165 | 35-40% | 108-132 | 80-90% |
Damage window = rank value +-10% (owner: "20% variance"); rank values 50/70/90/110/130/150 (DoT 40/56/72/88/104/120).
Area procs (novas, chains) hit each target for the full amount, up to `max_targets` (unchanged in `arpg_affix_effect`).

## 2. Engine (`Loot/AffixEffects.cpp`, pure parts in `Core/AffixEffects`)
- `EffectTotals` gains a damage total per effect: sources of one effect add their chances (cap 100%), damage = the average of
  the sources' damage % (a max cannot be removed again symmetrically on unequip). A source without a damage roll (Vows,
  `.arpg test effect`) counts as rank 1.
- **Global cooldown:** per player `procReadyAt`; a landed hit rolls the procs in a random order, the first that fires deals
  its damage and starts `Arpg.Proc.GlobalCooldownMs` (1000). Crushing blow and the heal procs share it.
- Damage = `PowerStat(AP, SP)` (already used by Unique powers) x damage %.
- **DoT-tick procs (new effects):** `dot_proc_nova` (shadow nova at the target), `dot_proc_chain` (shadow chain),
  `dot_proc_spread` (copies the ticking DoT's remaining damage to one enemy near the target). Rolled in
  `ModifyPeriodicDamageAurasTick`; same global cooldown.
- Spell-hit procs: unchanged trigger (the on-hit procs already fire on direct spell hits).

## 3. Storage
- `item_instance_arpg_affix` + column `value2` (damage %, 0 = derive from tier = rank middle).
- `item_instance_arpg_gem (item_guid PK, effect, rank, chance, damage)` - a crafted gem's roll.
- `item_instance_arpg_socket (item_guid, slot, effect, rank, chance, damage)` - copied from the gem when socketed (the gem
  item is destroyed by the core; the socket keeps only an enchant id).
- `item_instance_arpg_enchant (item_guid PK, effect, rank, chance, damage)` - the exotic enchant; slot 0 holds a display
  enchant id per effect.
- Migration: proc affix rows of existing items get a new chance from their stored tier (+ a damage roll) and display ids
  repaired at login (`AffixDisplayRepair`).

## 4. Gems
- One custom gem item per effect (prismatic, quality epic, "Unique-Equipped: <effect>" via `ItemLimitCategory`), Item-sparse
  hotfix rows like our other custom items; client patch rows: GemProperties (prismatic, display enchant id) and
  SpellItemEnchantment text ("Exotic: Fire Nova on hit"). Numbers on the tooltip come from ArpgUI (server line).
- The server reads GemProperties from its own DBC (`sGemPropertiesStore`), so build-client-patch also patches the server's
  GemProperties.dbc (keeping a `.blizzard` copy, like ItemRandomSuffix). Gem enchant ids only display (ApplyEnchantment skips
  ids the server has no row for).
- Upstream touch: two hooks in `WorldSession::HandleSocketOpcode`: `ArpgHooks::SocketGems(player, item, gems[3])` before the
  gems are destroyed (copies their rolls, refuses a second gem of an effect already worn: our own Unique-Equipped check) and
  `ArpgHooks::SocketGemsDone(player, item)` after (re-applies the item's lines if it is worn). A non-exotic gem over an
  exotic one deletes the socket row.

## 5. Enchants
- Workbench Enchanting option "Exotic enchant": pick effect + target item (bag or equipped) in the Workbench window
  (Imbue-style picker); the craft writes `item_instance_arpg_enchant`, sets slot 0. A new enchant replaces the old one.

## 6. Recipes and costs (Workbench)
- New `arpg_workbench` options for JC (755) and Enchanting (333): one per exotic effect allowed for that profession.
- Cost: `Arpg.Workbench.ExoticMaterials` x the bracket's base material (JC: the bracket's metal/gem family, Enchanting: dust)
  + gold `Arpg.Workbench.ExoticCopperPerLevel`; no catalysts, no rare drops. Skill gates as the other Workbench brackets.

## 7. Client patch
New display rows for the new chance values (effect affix lines), gem and enchant texts -> `build-client-patch.py`; the owner
installs the new MPQ (one step in OWNER-CHECKS).

## Heal procs (owner 2026-12-10)
- Chance scale 30-90%: rank 1 30-40% ... rank 6 80-90% (same brackets / tiers). HoT ticks roll at half chance (like DoT ticks).
- Damage moves to the new options: max(AP, SP) x the rank's damage window (50% -> 150%), not a share of the heal any more.
- They fire on direct heals and HoT ticks (both reach `Unit::DealHeal` -> OnHeal), only when the heal restores health
  (a tick on a full-health target does nothing). Same 1 s global cooldown; the old per-effect heal proc cooldown goes.

## Decided
- DoT-tick effects: "Withering" (shadow nova at the target), "Blighted" (shadow chain), "of Contagion" (spread).
- Rank by bracket mapping as in the table; heal procs use it too.
