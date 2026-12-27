- Stateless: the wanted node follows from the spawn's own entry (`GetGOData()->id`), its spawn id (hash: keep / which one), the players near and
  the zone. `Desired()` answers for both paths: `ArpgHooks::GoSpawnEntry` when the spawn is loaded or respawned by a pool, and a 2 s tick
  per real player for loaded ones (`GameObject::ArpgSetTemplate`: destroyed for and re-sent to clients). Nodes being looted, and all nodes
  while the player casts, are left alone.
- Data: `arpg_level_node` (weight 0 = only replaced), `arpg_level_material` (is_target 0 = only replaced). Settings `Arpg.Nodes.*`.
