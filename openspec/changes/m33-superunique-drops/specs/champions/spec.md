## MODIFIED Requirements

### Requirement: Champion and Superunique drops follow a level table
Every Champion or Superunique kill SHALL drop items per real player in reach whose quality is drawn from that kind's
table at the player's level, percentages set at levels and interpolated linearly between them (fractional rates); text
form `level:green/blue/unique[/epic]`. Champions: one roll on 1:95/5/0, 50:90/9/1, 90:80/15/5 (green / blue / Unique).
Superuniques (owner 2026-12-13): `Arpg.Superunique.DropCount` (3) rolls on green / blue / purple 1:90/9/0/1,
50:82/15/0/3, 90:75/20/0/5, each roll SHALL give an item (a missing purple base gives a blue, a missing blue a green);
plus one separate Unique roll on `Arpg.Superunique.UniqueTable` (1:1, 50:5, 90:10 %) and Salvaged Essences from
`EssencesAtLevel1` (1) to `EssencesAtLevel90` (3), linear, and one catalyst whose tier comes from
`Arpg.Superunique.CatalystTable` (lesser/greater/grand 1:100/0/0, 30:60/40/0, 60:20/50/30, 90:0/40/60). A Unique SHALL come as a base of its slot that becomes the
Unique on pickup (the Superunique's own Unique, else a random one). There SHALL be no bad-luck counter for these kills.

#### Scenario: Interpolated rates
- WHEN the player is level 70
- THEN a Superunique item roll is green 78.5%, blue 17.5%, purple 4% and the Unique roll 7.5% (unit test droptable_epic_column)

#### Scenario: Three items, every kill
- WHEN a Superunique is killed (default tables)
- THEN the kill event says drops=3 with three item ids, essences=N >= 1 and a catalyst (GM test 94)

#### Scenario: Catalyst tier by level
- WHEN a level 45 character's catalyst is rolled
- THEN it is Lesser 40%, Greater 45%, Grand 15% (unit test droptable_catalyst_spread)

#### Scenario: Unique bonus at level 45
- WHEN the Unique table is forced to 100% and a level 45 character kills a Superunique
- THEN the corpse holds 3 items + a Unique base, and looting it gives the Unique (GM test 94)

#### Scenario: No counter
- WHEN a Superunique is killed without a Unique
- THEN no per-character miss counter changes (the kill event has no misses=)
