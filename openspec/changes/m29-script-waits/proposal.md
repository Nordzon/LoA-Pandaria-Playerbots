# m29-script-waits

## Why
Owner 2026-12-12 in Uldaman: after clicking the Keystone, "the animation was just a few seconds and then waiting for the door.
Can you shorten this?" The stock script waits 27 s before Ironaya wakes and the Seal of Khaz'Mul opens.

## Scope
- Hook `ArpgHooks::ScriptTimerMs(name, def)`: a stock instance script asks mod_arpg for a wait by name; first user Uldaman's
  Ironaya seal (`Arpg.Script.UldamanIronayaSealMs`, 4000 ms; -1 = stock 27 s). More script waits can use the same hook.
