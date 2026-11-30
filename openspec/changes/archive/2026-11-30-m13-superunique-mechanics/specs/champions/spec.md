## ADDED Requirements

### Requirement: Superuniques cast telegraphed ground mechanics
Every Superunique SHALL have two ground mechanics picked by its id from the enabled shapes (circle, cone, square, triangle,
nova, checkers, X, spiral, lane, half-moon, meteors): one interruptible, one not, alternating in a fight. A mechanic SHALL
be a cast of `Arpg.Mechanic.CastMs` (5 s) on the Superunique, rooted, aimed at the real player even when a pet holds
aggro, with Earthquake markers built only from circles that stay where they were cast. An interrupted interruptible
mechanic SHALL do nothing; otherwise every circle SHALL explode and everyone inside circles `HitZonePct` (95%) of the drawn
radius SHALL lose `HitPct` (90%) of current health (never the last point), the loot companion half of that.

#### Scenario: Not interruptible
- WHEN a non-interruptible circle is cast on the character, even if the cast is broken
- THEN after 5 s the character is hit (GM test 73)

#### Scenario: Interrupted
- WHEN an interruptible square is interrupted during its cast
- THEN its markers vanish and nobody is hit (GM test 73)

#### Scenario: Dodged
- WHEN the character leaves the area before the end
- THEN the mechanic ends "dodged" with no hit (GM test 73)

#### Scenario: Fair zones
- WHEN a point lies on the drawn edge of a circle
- THEN it is not hit, while the middle of every filled shape still is (unit tests mechanics_hit_zone_*)

### Requirement: Superunique skills come from a pool, with a short stun from level 60
A Superunique SHALL get two targeted skills from `arpg_superunique_skill` (stable per id, level-gated) and, for a player of
`Arpg.Mechanic.StunLevel` (60) or higher, a fifth skill: a stun of at most `StunCapMs` (2 s).

#### Scenario: Below and above level 60
- WHEN a Superunique spawns for a level 30 character, THEN it has 2 skills; for a level 65 character, 3 (GM test 73)
