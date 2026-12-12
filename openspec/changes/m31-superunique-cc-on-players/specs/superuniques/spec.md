## ADDED Requirements

### Requirement: Superunique crowd control on a player fades within a window
Crowd control a live Superunique puts on a player SHALL be full length when it is the first from that Superunique on that
player, opening a window of `Arpg.Superunique.CcOnPlayerWindowMs`; every later crowd control from the same Superunique on
the same player while the window is open SHALL last `Arpg.Superunique.CcOnPlayerPct` % less, measured from the spell's own
duration. After the window closes, the next one SHALL be full again and open a new window.

#### Scenario: Frostbolt slows twice within 30 seconds
- WHEN a Superunique's Frostbolt (15 s slow) hits a player and hits him again 12 s later
- THEN the first slow lasts 15 s and the second 7.5 s

#### Scenario: Window over
- WHEN the next Frostbolt from that Superunique lands 31 s after the first
- THEN it lasts the full 15 s and opens a new window
