## ADDED Requirements

### Requirement: Champion and Superunique drops follow a level table
Every Champion or Superunique kill SHALL drop one item per real player in reach whose quality is drawn from that kind's
table at the player's level: green / blue / Unique percentages set at levels (default Superunique 1:90/9/1, 50:80/15/5,
90:70/20/10; Champion 1:95/5/0, 50:90/9/1, 90:80/15/5) and interpolated linearly between them (fractional rates). A Unique
SHALL come as a base of its slot that becomes the Unique on pickup (a Superunique's own Unique, else a random one). There
SHALL be no bad-luck counter for these kills.

#### Scenario: Interpolated rates
- WHEN the player is level 70
- THEN a Superunique drops green 75%, blue 17.5%, Unique 7.5% (unit test droptable_interpolates_fractional_rates)

#### Scenario: Forced outcomes
- WHEN the table is set to a single point "1:0/100/0" (or "1:0/0/100") and a Champion / Superunique is killed
- THEN the corpse holds one blue (or a Unique base) and the kill event says drop=blue (drop=unique) (GM tests 30, 31)

#### Scenario: No counter
- WHEN a Superunique is killed without a Unique
- THEN no per-character miss counter changes (the kill event has no misses=)
