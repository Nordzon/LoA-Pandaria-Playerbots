# m60-strong-purples
Owner 2026-12-26 (Ranira, 63): the purple of a Superunique was "Belt of the Dark Bog" (item level 71, 25 Nature Resistance), weaker than
the blue belt worn (88). "This felt like shit lol"

- There are almost no real epics that need level 61-69, so the pick falls back to level 60 raid gear (item level 60-92), while blues of
  61-63 are Outland gear (88-94).
- Purples of our own rolls (Superuniques, Champions, Treasure Goblins, Rifts: all through `FloorItem`) whose item level is below the usual
  blue of the loot level become the scaled-down epic of the same slot, type and main stat (`arpg_blank`, 115-136 at 61-69). No better one
  for the slot: another slot is picked.
- Resistance gear is no longer a candidate for any of our picks. Real drops of raids stay as they are; drop chances do not change.
- Measured, 300 picks per level: none weaker at 61-68, 70, 75, 80. At 69 the usual blue is a Northrend dungeon one (130), so the
  scaled-down epics (115-136) can be below it for that one level.
- `Arpg.Loot.StrongPurples` (1).
