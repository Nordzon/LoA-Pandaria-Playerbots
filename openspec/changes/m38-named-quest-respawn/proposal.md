# m38-named-quest-respawn: named quest mobs back in 30 s

## Why
Owner 2026-12-16: "exempt NAMED quest mobs, make it 30 seconds. Example: I have to kill Grol now. Don't include ordinary
mobs that are part of a quest please like boards and such." Since 2026-12-13 every open-world monster waits at least
`Arpg.Respawn.MinSeconds` (180 s), which overrode the 20 s quest respawn of 2026-12-08 - a named target someone (a bot)
just killed keeps the player waiting 3 minutes.

## Scope
- World table `arpg_named_quest_mob`, rebuilt by SQL from the world data: open-world creatures with 1-3 spawns outside
  instances, no NPC function, that are a quest kill target, give kill credit for one, or drop a quest-only item
  (2,251 entries, e.g. Spirit of Grol, Hogger, Illycor). Objects are never in it.
- Respawn hook (`Scaling/WorldScaling` RespawnDelayHook): those spawns respawn after `Arpg.Respawn.NamedQuestSeconds`
  (30, 0 = off) in the open world; everything else as before. Loaded at startup and `.arpg reload`.
- GM test: Hogger probes `respawn=30` (10-world-scaling, new spot `elwynn-hogger`).

Heuristic limits: "1-3 spawns" also takes in a few plain monsters whose entry happens to be rare (e.g. Northshire's two
Diseased Timber Wolf spawns); renamed variants with many spawns stay at 180 s.
