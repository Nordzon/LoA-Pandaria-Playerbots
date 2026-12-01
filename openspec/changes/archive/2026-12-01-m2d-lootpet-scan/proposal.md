# m2d-lootpet-scan

**Why:** owner 2026-12-01 (Warlock): the companion skipped corpses "seemingly randomly". Cause: it only queued corpses from
the core's OnCreatureKill, which fires only when the player lands the killing blow, so demon (and party) kills were missed.
Also, a re-summon (zoning, falling 80 yd behind) dropped the corpse it was heading to.

**Scope:** `LootPet.cpp` scans every 2 s for corpses within `Arpg.LootPet.ScanRadius` (40) that `Player::IsAllowedToLoot`
allows, queues them nearest first (no duplicates; a `done` list so corpses with quest items left are not revisited; the first
scan after switching on only notes what lies around). Re-summon puts the current corpse back first. Test hook:
`.arpg test pack <char> <entry> <n> kill loot other` (the creature dies by itself with the player as loot owner).
