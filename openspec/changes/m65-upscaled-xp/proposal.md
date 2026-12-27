# m65-upscaled-xp

**Why (owner 2026-12-27):** "Just killed a superunique in eastern plagelands and got shit exp even rested?" The kill paid 840 x 7 =
5,880 at level 64. The core's kill XP is (level x 5 + a flat amount of the continent); the old world has the 1-60 amount (45, Outland
235, Northrend 580), so everything scaled past 60 there paid a third less at 61-70 and less than half from 71.

**What:** the flat amount follows the lower of the monster's and the player's level when that is above the continent's
(`Arpg.Scale.XpByLevel` 1). Same formula hook for ordinary monsters, Champions, Superuniques, dungeons and gathering XP. Never lowers XP.
Owner: "build the fix and restart". The 7x of Superuniques stays.
