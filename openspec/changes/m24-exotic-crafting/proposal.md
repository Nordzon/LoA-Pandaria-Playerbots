# m24-exotic-crafting

## Why
Owner 2026-12-10: the exotic affixes (spell procs, poison on hit, heal procs and the other non-stat lines) should also be
craftable as **Jewelcrafting gems** and **Enchanting enchants** at the Workbench, for a large stack of base materials with
nothing rare to farm. And "a 3% trigger rate is just feels bad": nothing SHALL proc below 20%; procs are capped by a 1 s
global cooldown instead of a low chance.

## Decisions (owner answers 2026-12-10)
1. Procs get a cooldown: **one 1 s global proc cooldown per player** (any affix / gem / enchant proc starts it).
2. Gems are **Unique-Equipped per effect**; different effects mix freely. The same effect from affix + gem + enchant adds
   up, capped at 100% chance.
3. Damage comes from **max(attack power, spell power)** x the rolled damage %, for the current affixes too (not a share of
   the hit any more). The current affixes switch to the new chance scale and join the gem / enchant pool.
4. Dropped affixes are lifted to the new scale (existing items migrated).
5. Exotic gems are **prismatic** (fit any socket, including the Socketed affix's).
6. Enchants by slot: weapon = on-hit / spell-hit / DoT procs, off-hand + shield = when-struck, gloves + bracers = heal procs
   (the non-proc exotics follow their affix slot mask).
7. Recipes live on the **Workbench** (like the other professions), costed in base materials of the bracket. Ranks roll:
   rank 1 = 20-30% chance, rank 2 = 30-40% ... rank 6 = 70-80%; DoT procs half (10-15% ... 35-40%). Damage rolls within
   a 20% window of the rank's value (50% -> 150%; DoT 40% -> 120%). Re-crafting for a better roll is the "feels good" part.

## Scope
- Proc engine: new chance / damage scale, power-based damage, 1 s global cooldown, per-item damage roll, DoT-tick procs (new).
- Affix rescale of the proc affixes + migration of existing items + client display rows for the new values.
- Exotic gems (custom prismatic gem items, socket hook, Unique-Equipped per effect), JC Workbench recipes.
- Exotic enchants (Workbench Enchanting applies to a chosen item, permanent enchant slot), Enchanting recipes.
- ArpgUI tooltip lines for gem / enchant values.

## Out of scope
Unique powers (keep their own cooldowns), reforging, belt buckles. Superunique drops are m24b.
