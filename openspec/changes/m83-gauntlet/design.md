# Design
- **Empty dungeon:** new hook `ArpgHooks::CreatureSpawnBlocked(map)` in `Creature::LoadCreatureFromDB`; true for a Gauntlet
  instance, so its stock monsters never exist (no despawn flicker, no respawn rows). Objects (braziers, barrels) stay.
- **Which instance:** "enter" notes the character as pending and lets go of its old binding to map 389 only. The first creature
  load of the new instance happens while the character is linked to the map, before it is in the world: that starts the run.
- **Opponents** are ordinary live Superuniques under a pseudo zone key (0x80000000 + instance id) without a pool, so the tick runs
  their skills and alerts but never spawns anything by itself. `Live.instanceId` keeps other instances apart.
- **No double scaling:** AutoBalance skips every creature of a Gauntlet (`ArpgHooks::InstanceScaleSkip`); `Scaling::Pin` alone sets
  the strength. Spell damage follows the open-world rule (m59). Only the party-size health of `arpg_party_scale`, relative to one
  player, is added.
- **Spacing:** only one exists at a time, so two can never be pulled. Spots are where stock monsters stand, 55+ yd apart.
- **Lava:** the existing rule of the movement skills (`ClearWay`: no wall, ledge, water or lava) holds here too.
- **XP:** capped and counted in `OnGiveXP` per character (after the group share, before rested XP).
- **Restart / timeout:** a run lives in memory. Whoever is in map 389 with an open return position but no run goes home.
