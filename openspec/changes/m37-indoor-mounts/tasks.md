# m37-indoor-mounts tasks
- [x] 1 Generator `gen_indoor_mounts.py` -> `2026_12_16_18_arpg_indoor_mounts.sql` (343 ground mounts, 118 instance maps)
- [x] 2 `Character/IndoorMounts` (clear / restore OUTDOORS_ONLY), startup + `.arpg reload`, `Arpg.Mount.IndoorGround`
- [x] 3 `.arpg test indoormount <spell> [map]`, GM test lines
- [x] 4 Client patch: `SpellMisc.dbc` OUTDOORS_ONLY cleared for the same spells
- [x] 5 Build, GM test, full run green, client patch rebuilt + installed, commit
- [ ] 6 Owner check: ground mount in a cave and a dungeon works, a flying mount is refused there
- [ ] 7 Merge delta, archive
