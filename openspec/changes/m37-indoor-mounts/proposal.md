# m37-indoor-mounts: ground mounts in caves, dungeons and raids

## Why
Owner 2026-12-16: "can we make underground areas where mounts are not really allowed to allow grounded mounts (but not
flying ones). Basically allows me to run mounted in dungeons and caves and the like."

## Scope
- Ground-only mount spells (MountType capabilities: ground flag only, no flying) lose SPELL_ATTR0_OUTDOORS_ONLY, on the
  server (`Character/IndoorMounts`, at startup / `.arpg reload`, originals restored when off) and in the client patch
  (`SpellMisc.dbc` Attributes, `build-client-patch.py`) - the client checks it before casting.
  List: world table `arpg_indoor_mount` (343 spells) from `sql/tools/gen_indoor_mounts.py` (SpellEffect APPLY_AURA
  MOUNTED -> MountType -> MountCapability flags).
- Dungeon and raid maps get `instance_template.allowMount = 1` (118 maps; originals kept in
  `arpg_instance_allowmount_orig`). Flying mounts still cannot be used there: they stay outdoors-only.
- Config `Arpg.Mount.IndoorGround` (1). Test `.arpg test indoormount <spell> [map]`.

Not touched: dual ground/flying mounts (they keep the outdoors rule), battlegrounds / arenas (map types 3, 4), entering
combat dismount rules.
