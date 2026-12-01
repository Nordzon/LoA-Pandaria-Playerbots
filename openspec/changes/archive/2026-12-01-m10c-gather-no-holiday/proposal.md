# m10c-gather-no-holiday

**Why:** owner 2026-12-01: GatherMate2 showed piles of "Brightly Colored Egg" on the minimap (Noblegarden spawns, 3,267 of
them) - "they just take space on the minimap, I can't see any value". Holiday spawns only exist while their event runs.

**Scope:** `gen_gather_data.py` skips gameobjects in `game_event_gameobject` and lists their spots in Data.lua `remove`;
ArpgGatherData deletes those spots from GatherMate2 before injecting (data version bumped so it imports once more).
Client addon only; no server change.
