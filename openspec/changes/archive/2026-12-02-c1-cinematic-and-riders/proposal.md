# c1-cinematic-and-riders

**Why:** owner 2026-12-02 (Morda, Pandaren monk, Stonetalon): mobs and a Superunique "out of range" while standing next to
them; long-running cutscene trouble (auto-attack lost after cutscenes, relog fixes it).
- Gnome Wing Commanders (42017) are Gnomish Bomber pilots; 17 static spawns hang in mid-air without a bomber (upstream's
  loose-riders pass left them). Client draws them on the ground, server keeps them ~40 yd up.
- Square Superuniques copy a random nearby monster's position, so one took such a mid-air spot.
- Core CinematicMgr: the cutscene camera becomes the player's viewpoint and is only released by CMSG_COMPLETE_CINEMATIC;
  a cutscene started over another one leaves the first camera as viewpoint; no timeout; the camera pointer is not cleared.

**Scope:** SQL `2026_12_02_01_arpg_loose_riders.sql`; Superuniques.cpp ground check; core patch (CODEMAP upstream touch c1);
`.arpg test unitstate` shows `on_cinematic` / `viewpoint`, `fix` ends the cinematic. Test 16.
