# m48-filter-dismantle
**Why (owner 2026-12-25):** the loot filter can sell a caught item for gold but not turn it into essences: "add a dismantle option and expose in the UI as selectable".

**What:** new rule action `dismantle`. The item leaves the loot and its Salvaged Essence goes into the bags (by mail when they are full), same amounts and limits as the companion's Salvage (`Arpg.Salvage.*`). A dismantle rule skips what can't be dismantled (no affixes, epics above `MaxQuality`), so the next rule decides. Quest items and Uniques stay protected. Selectable in the "New rule..." window; the filter list shows it.

**Not in scope:** new presets or quick buttons.
