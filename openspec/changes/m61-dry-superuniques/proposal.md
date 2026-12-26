# m61-dry-superuniques
Owner 2026-12-26 (Zangarmarsh): "just fought a superunique in water ... We were on the surface, things were being drawn underwater ...
force the game to spawn superuniques at least 10 yards from water please."

- The client paints ground markers on the ground = the lake bed. No Superunique appears within `Arpg.Superunique.WaterDistance` (10) yards
  of water deeper than 0.3 yd: a dry one of its own points, else level dry ground within 60 yd, else another Superunique in 30 s.
  Spots next to a random monster (squares) follow the same rule. It roams only as far as that distance is kept.
- Not covered: a player who drags it into water. GM spawns (`.arpg superunique spawn`) stay where asked.
