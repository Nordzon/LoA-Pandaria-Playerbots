# m54-superunique-movement (1, 3, 5, 7 approved 2026-12-26; 2, 4, 6, 8 are drafts)

Owner 2026-12-26: Superunique skills that pull you in, push you out, or move you sideways or to a random place. No stuns of any
sort, they only challenge your movement.

## Rules for all of them
- You keep control: suction and wind only add drift (always weaker than your current run speed, also while slowed). Pushes are a
  short hop.
- The movement itself does no damage. The danger is the ground shape that is filling at the same time.
- After a push, yank or blink at least 2 s are left to react.
- Never over a ledge, into deep water or through a wall: if the landing spot is not safe, the move is shorter or skipped.
- One movement skill per Superunique (fixed, like its other skills), used about every third ground skill. From level 15.
- Cast bar, countdown and hint as now. The interruptible (orange) ones can be kicked.

## Skills
| # | Name | What it does | Paired with | What you do |
| --- | --- | --- | --- | --- |
| 1 | **Undertow** (pull) | Suction towards the monster for the whole cast | circle around the monster | run outward early |
| 2 | **Hook** (pull) | A lane fills; whoever is still in it is yanked to the monster | the double cross right after | sidestep the lane, or get out of the melee gaps fast |
| 3 | **Shockwave** (push) | Halfway through the cast you are thrown 12 yd away | nova rings | find a safe band after landing |
| 4 | **Headwind** (push) | Wind away from the monster | a wall of fire: outer ring at 20-30 yd | run against the wind |
| 5 | **Crosswind** (side) | Wind from one side, turning around halfway | checkers | keep correcting to stay on your square |
| 6 | **Carousel** (side) | You are dragged around the monster in a circle | six cones | walk against the turn to stay between two cones |
| 7 | **Displace** (random) | You blink to a random spot 8-15 yd away | meteors | look around, step into the nearest gap |
| 8 | **Trade Places** (random) | You and the monster swap positions, and it turns around | half-moon | run through behind it |

## First batch (owner 2026-12-26: "build those four first")
1, 3, 5 and 7. 2, 4, 6, 8 once the feel is right.

## Technical
- 1, 4, 5, 6: the client's movement force (`Player::SendApplyMovementForce`, already used by Blade Lord Ta'yak in Heart of Fear).
  Must be removed on hit, death, teleport, logout, interrupt and when the monster dies.
- 2, 3: `KnockbackFrom`, distance checked against walls and ledges first. 7, 8: near teleport to a checked spot.
- Bots and the companion: pushed and pulled only if they are the target; the first version moves real players only.
- No client patch needed; new hints only.
