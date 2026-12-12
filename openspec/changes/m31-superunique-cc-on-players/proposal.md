# m31-superunique-cc-on-players

## Why
Owner 2026-12-12: "if the superunique has a Slow ability, things get REAL messy very fast". Superunique Frostbolt slows
50% for 15 s every 12 s, so a player near it was slowed all the time and could not leave ground effects or kite.
Owner rule: "during a 30 second window, every subsequent CC from the same superunique on the player will be reduced by 50%".

## Scope
- Crowd control (stun, fear, root, snare, confuse, silence, pacify, charm, transform) a live Superunique puts on a player:
  the first is full and opens a window; every later one from the same Superunique within the window is shorter.
- Numbers in `arpg.conf`: `Arpg.Superunique.CcOnPlayerWindowMs` (30000, 0 = off), `Arpg.Superunique.CcOnPlayerPct` (50).
- New and refreshed auras alike; the spell's own duration is the base.
- Not in scope: Champions, normal monsters, crowd control on Superuniques (m18 already).
