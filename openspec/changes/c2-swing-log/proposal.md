# c2-swing-log: log attack and equip packets to find lost auto-attack

## Why
Owner 2026-12-02 (Death Knight Moyrok, level 9, dual-wielding axes): auto-attack stopped working after equipping a weapon and a
belt at a vendor; a few minutes later it worked again. Earlier reports (monk 2026-11-29, cutscenes) said a relog fixed it.
`.arpg test unitstate` showed nothing stuck on the server. Reading the code: nothing of ours runs on equip (any-weapon grants
only at login / level-up, Auto Attack 6603 has no weapon requirement, no add-on hooks equipping). What is missing is the
client's side: does it stop sending the attack request, or does the server refuse it?

## Scope
- `Character/SwingLog.cpp`: a ServerScript packet hook. For real players, one server-log line per CMSG attack / stop-attack /
  equip / swap / sell packet with the character's state, and the server's attack answers (start, stop, swing error, cancel
  auto-repeat) for 3 s after it.
- `Arpg.Test.SwingLog` (default 1, `.arpg config set`).
- No fix yet: the next time it happens, the log shows where it breaks.
