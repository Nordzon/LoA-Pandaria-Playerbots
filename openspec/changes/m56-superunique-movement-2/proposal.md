# m56-superunique-movement-2
Owner 2026-12-26: "yeah, build all four now ... the ones we have feel great". Second batch of `m54-superunique-movement`, same rules
(no stun, the move itself does no damage, never over a ledge, one movement skill per Superunique, every third ground skill from level 15).

| Skill | What it does | Shape | Kick | What you do |
| --- | --- | --- | --- | --- |
| **Hook** | A lane fills in 2 s; whoever is still in it is yanked to the monster, then the double cross starts. Dodged: nothing follows | lane, then double cross | no | sidestep |
| **Headwind** | Wind away from the monster | wall of 12 fire blocks 13-23 yd around it | yes | run in against the wind, or out past the wall |
| **Carousel** | Dragged around the monster (random direction) | six cones | yes | walk against the turn |
| **Trade Places** | You and the monster swap, half a second later a half-moon fills in front of it | half-moon, reaches past you | no | run through behind it |

- Every Superunique now has one of eight: which one a given Superunique has changes once.
- Headwind and Carousel stop pushing at an edge (more than 3 yd down). Trade Places is skipped (half-moon only) if the way between is not clear.
- Fixed on the way: the lane, half-moon and single cone start 2 yd behind the monster; standing inside it was safe (test 99, 2026-12-26).
- The wall is drawn with the square art: no client patch, only the addon hints.
- Settings: `Arpg.Move.HookMs` 2000, `HeadwindSpeed` 3.5, `SpinSpeed` 2.5; wall size in `arpg_mechanic_shape` 'wall'.
