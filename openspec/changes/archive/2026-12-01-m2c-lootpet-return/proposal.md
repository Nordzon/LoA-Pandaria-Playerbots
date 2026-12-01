# m2c-lootpet-return

## Why
Owner 2026-12-01: "can we make it move back into position next to the character as soon as it loots? It sometimes sits on
corpses and prevents me from grabbing quest loot". After the last queued corpse the companion only switched to follow, and a
follow does not move a pet already in range, so it stayed on the corpse (whose personal quest drops are left for the player).

## Scope
- LootPet Tick: after the last corpse, walk to the follow spot beside the player (2 yd, behind-left), then follow again
  (within 3 yd, or after `Arpg.LootPet.ReachTimeoutMs`). Event "lootpet returns dist=N".
- `.arpg lootpet info` gains `dist=` (pet to player, yards). GM test 34 checks it.
