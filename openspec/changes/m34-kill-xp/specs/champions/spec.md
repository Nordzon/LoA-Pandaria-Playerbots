## ADDED Requirements

### Requirement: Champion and Superunique kill XP
A Superunique kill SHALL give `Arpg.Superunique.XpMult` x the core's kill XP and a Champion kill `Arpg.Champion.XpMult` x
(rounded; a multiplier of 0 or 1 SHALL leave the core's XP). Other monsters SHALL keep the core's XP.

#### Scenario: Superunique kill
- WHEN a player kills a live Superunique with XpMult 5
- THEN the event recorder shows `kill_xp kind=superunique mult=5.00` and the XP is 5x the core's base

#### Scenario: Champion kill
- WHEN a player kills a Champion with XpMult 2
- THEN the event recorder shows `kill_xp kind=champion mult=2.00`
