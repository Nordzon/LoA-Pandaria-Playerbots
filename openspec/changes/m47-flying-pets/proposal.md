# m47-flying-pets: Wild Imps and the loot companion leave while flying

## Why (owner 2026-12-25)
"All these stay on the ground as I'm flying, pull mobs": they should go and come back with the mount, "much like the demon pet".

## Scope
- Same rule as the core uses for the demon (`Unit::Mount`): only a FLYING mount puts them away; a ground mount does not. Druid
  flight forms (companion) and taxi flights count too.
- Wild Imps (55659) are despawned and re-summoned on landing with the casts they had left (`Character/FlyingPets`; core touch:
  `npc_wild_imp` GetData/SetData). Death or logout while flying drops them.
- The companion's `Tick` despawns it and forgets corpses left behind; the normal summon brings it back.
- Settings: `Arpg.Warlock.ImpsHideFlying 1`, `Arpg.LootPet.HideFlying 1`.
- Not in scope: the Vow bodyguards (they stay on the ground too).