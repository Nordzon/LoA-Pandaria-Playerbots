# m2e-lootpet-respawn: the loot companion skips corpses of respawned mobs

## Why
Owner 2026-12-02 (Moyrok, Coldridge): "my pet is skipping some of the corpses". Events showed kills with loot but no
"lootpet queued". A creature keeps its GUID across respawns; the companion remembers its last 200 visited corpses by GUID,
so the corpse of a mob killed again after its respawn counted as already visited and was skipped silently.

## Scope
- OnCreatureKill: drop the killed creature's GUID from the visited list before queuing (event "lootpet respawned corpse=").
- Not changed: the 2 s corpse scan (kills by others) still trusts the visited list.
