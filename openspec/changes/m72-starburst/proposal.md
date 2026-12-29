# m72-starburst
Why (owner 2026-12-29, about the red cone): "Can you rework this ground skill, it's really pointless as is ... it's a joke to step out of.
Make sure whatever you make is a threat to long range dps as well." The cone was only as long as the distance to the target: about
8 yd long and 5 yd wide in melee, one wedge to sidestep at range.

Scope
- A Superunique's big cone becomes the Starburst: six cones around it, one aimed at the player, reaching 20 yd past the player,
  plus a 9 yd blast at its feet (melee has to move too).
- A second wave (2.5 s) from the same spot hits the gaps of the first. Safe is the ground that just burned. Each wave hits like any
  big skill (90% of current health, never lethal). A kick on the first wave of an interruptible one stops both.
- `Arpg.Mechanic.Starburst`, `StarburstPast`, `StarburstWaveMs`; warning texts in ArpgUI. Existing client art, no client patch.
- Owner 2026-12-30: 'Can you also rework the "just a rectangle going out" skills as well'. A Superunique's big lane becomes the
  Crossfire: three beams through the player, 2.5 s later three across where the player stands by then, 2.5 s later both as a grid.
  The small lane is one grid. `Arpg.Mechanic.Crossfire`, `CrossfireWaveMs`.
Not in scope: the small cone (already six), Hook's lane, dungeon bosses' cone and lane.
