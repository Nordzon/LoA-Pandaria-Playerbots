## ADDED Requirements

### Requirement: Superunique Lob
Every Superunique SHALL throw a Lob at its target every `Arpg.Lob.EveryMinMs`-`EveryMaxMs` while in combat, on its own timer;
when the Lob and a ground skill are due at once, the Lob SHALL go first. The Lob SHALL have no cast bar, SHALL NOT be
interruptible, SHALL land `Arpg.Lob.FlightMs` after the throw whatever the distance, at the spot where the target stood when
it was thrown, and SHALL leave a pool `Arpg.Lob.PoolRadius` yards in radius for `Arpg.Lob.PoolMs`.

#### Scenario: Same flight time near and far
- WHEN a Superunique throws a Lob at a character 3 yards away and later at one 30 yards away
- THEN both pools appear 2.5 seconds after their throw

#### Scenario: Dodged by moving
- WHEN the character walks 10 yards away during the flight
- THEN the pool lands where the character was and the character gets no effect

### Requirement: Lob landing marker and launch point
When a Superunique throws a Lob, a marker (`Arpg.Lob.MarkerArt`, `Arpg.Lob.MarkerRadius` yards) SHALL lie where it will land
until the pool appears, and the missile SHALL start `Arpg.Lob.LaunchHeight` yards above the Superunique (0 = from the
Superunique itself), so it can be seen in melee range.

#### Scenario: Marker and high launch
- WHEN a Superunique throws a Lob with `Arpg.Lob.MarkerArt` 84999 and `Arpg.Lob.LaunchHeight` 8
- THEN the throw record says `launch=above marker=84999`, and the marker is gone when the pool appears `Arpg.Lob.FlightMs` later

### Requirement: Lob pools
A Superunique's Lob SHALL always have the same colour, chosen from its name and creature type. While a player or pet stands
inside a pool it SHALL carry that colour's debuff: damage over time of `Arpg.Lob.TickPct` percent of maximum health per
second in the colour's magic school (pets `Arpg.Lob.PetPct` percent of that), plus green: nothing, red: nothing, blue: 50%
slower, purple: silenced, gold: 50% less chance to hit with attacks and spells, storm: disarmed. Stepping out SHALL remove
the debuff at once; stepping back in SHALL apply it again.

#### Scenario: Standing in a purple pool
- WHEN a character with 10000 maximum health stands in a purple pool for 3 seconds
- THEN the character is silenced and takes about 1000 shadow damage per second (less with shadow resistance or magic
  damage reduction)

#### Scenario: Stepping out
- WHEN the character leaves the pool
- THEN the silence and the damage stop within half a second
