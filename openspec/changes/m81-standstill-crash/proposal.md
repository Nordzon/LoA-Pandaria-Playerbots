# m81-standstill-crash
Why: the worldserver stopped while the owner played (2027-01-01 12:12:36, `Spline.h:199 prev_length <= new_length`). The loot companion follows at 115% of the
player's run speed; the player was slowed to zero (stored as 0.0000005), so the pet's path had a duration beyond int32 milliseconds.

Scope: the following companion never runs below normal speed; `MoveSplineInit::Launch` (upstream, `// ARPG:`) does not start a path slower than 0.001 yd/s,
for any unit (falls excepted, they do not use the velocity).
Not in scope: which effect slowed the owner (not in the dump).
