# m11-crafting

## Why
Owner 2026-11-30: "Do professions offer the option to craft blank bases with the affixes? ... So a Blacksmith can gear
themselves. Green bases, Blue bases that consume a fair amount of resources, Epics on an ever steeper resource curve past
level 60 ... I want crafting to be worth it." Decisions (same day): (1) do the Workbench, (2) drop the automatic catalyst use
on normal recipes, (3) Enchanting "Imbue" with all three actions, Enchanting required, in addition to normal enchanting;
both as real windows like the base game's crafting UI (ArpgUI), not dialogue. Test coverage as usual; one step at a time.

## Scope
1. Normal recipes no longer consume catalysts (Arpg.Catalyst.AutoUse, default 0).
2. Workbench (companion > Professions > <profession> > Workbench): the profession's blank bases (its slots / armour and
   weapon types) at the character's 10-level bracket, green / blue / epic (epic from bracket 60); skill gate per bracket;
   costs = that bracket's materials (bars, leather, cloth, gems ...) + gold; blue ~3x + a catalyst; epic steep (8x at 60 ..
   15x at 90) + a Grand catalyst. Result rolls the most affixes for its quality.
3. Enchanting Imbue (Enchanting skill required): pick an item and one affix line: reroll it (essences + Lesser catalyst,
   skill 150), raise it one tier up to the level cap (Greater catalyst, skill 300), add an affix of your choice to a free
   slot (Grand catalyst, skill 450).
4. ArpgUI windows for the Workbench and Imbue (server data lines + player commands, like the loot filter).
5. GM tests + unit tests, docs.

## Later (owner's list, after crafting)
Triple the companion's exchange costs; Superunique ability pool + telegraphed ground mechanics (circles / cones / squares /
triangles, two per Unique, 90% current-health hits, interrupt or move); Champion / Superunique drop tables by level
(SU 90/9/1 -> 80/15/5 -> 70/20/10, Champion 95/5/0 -> 90/9/1 -> 80/15/5, interpolated) and no bad-luck counter.
