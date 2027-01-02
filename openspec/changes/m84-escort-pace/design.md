# Design
- Two movement systems carry every escort: `npc_escortAI` (C++ scripts) and `SmartAI` paths (data). Both call
  `ArpgHooks::EscortPace` when a path starts and every 500 ms on it, `EscortPaceEnd` when it ends; the module sets the run speed.
- What counts: C++ = started for a player (`Start(..., playerGUID, quest)`); data = the creature's script both starts a path
  (action 53) and completes a quest (15, 26, or the path's quest) that the player has incomplete.
- Waiting = a very low speed, not a pause: nothing to resume, and scripts that pause on their own are not disturbed.
- Speed changes resend the movement, so changes under 3 % are skipped.
