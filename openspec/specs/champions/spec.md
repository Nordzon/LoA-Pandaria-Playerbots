# champions Specification

## Purpose
TBD - created by archiving change m3-champions-superuniques. Update Purpose after archive.

## Requirements

### Requirement: Champion power follows the player's level band
Champions and Superuniques SHALL take their level offset, health and damage multipliers, monster-affix count and minion count
from the `arpg_monster_band` row for the player's level, and SHALL never be below the player's level.

#### Scenario: Fresh character meets a Champion
- WHEN a level 5 character is near a newly spawned Champion
- THEN the Champion is level 5 with 2.0x health, 1.15x damage, exactly 1 soft monster affix and 1 minion

#### Scenario: Endgame Champion
- WHEN a level 90 character is near a newly spawned Champion
- THEN the Champion is level 90 (capped) with 3.0x health, 1.5x damage and exactly 2 monster affixes

### Requirement: Monster affixes unlock by level and never one-shot
Monster affixes SHALL only appear from their unlock level (soft 1, Enchanted 15, Arcane Caster 25), with at most one Enchanted
affix per Champion, and affix damage SHALL be a share of the player's max health, always less than the player's max health.

#### Scenario: No explosion below 15
- WHEN a Champion spawns for a level 12 character
- THEN its affix is one of Extra Strong, Extra Fast or Stoneskin

#### Scenario: Death explosion is a share of health
- WHEN a Fire Enchanted Champion dies next to a level 40 character with 100,000 max health
- THEN the explosion deals 25,000 damage

### Requirement: Kills restore health and power
A Champion kill SHALL restore `orb_pct` (20%) of the killer's max health and max power, a Superunique kill 40%.

#### Scenario: Health orb
- WHEN a character at 30% health kills a Champion
- THEN the character is at 50% health right after the kill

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

### Requirement: Superuniques cast telegraphed ground mechanics
Every Superunique SHALL have two ground mechanics picked by its id from the enabled shapes (circle, cone, square, triangle,
nova, checkers, X, spiral, lane, half-moon, meteors): one interruptible, one not, alternating in a fight. Nova and X SHALL centre on the Superunique; the spiral (owner 2026-12-06) and the other centred shapes on the player. (Owner 2026-12-06: the nova has four rings - 0.45/0.9/1.35/1.8 x size, safe gaps between - and the X is five X's in an X, reaching about twice as far.) A mechanic SHALL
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

### Requirement: Ground skills show their exact area
With `Arpg.Mechanic.Shapes` on, a ground skill SHALL draw one flat shape under its other effects, red when it cannot be interrupted
and orange when it can, and SHALL hit exactly the characters inside that outline when the cast ends (up to half a yard inside it).

#### Scenario: Inside the outline
- **WHEN** a circle of radius 8 yd ends and the character stands 6.5 yd from its middle
- **THEN** the character is hit

#### Scenario: Outside the outline
- **WHEN** the same circle ends and the character stands 9.5 yd from its middle
- **THEN** the character takes no damage

#### Scenario: Interrupted
- **WHEN** an interruptible ground skill is interrupted
- **THEN** its shape disappears with the other markers and nobody is hit

#### Scenario: Drawing and hit agree
- **WHEN** the client art and the server's hit rule are compared on a grid for all 11 shapes
- **THEN** every point is inside both or outside both

### Requirement: Lob pools show their full area
With `Arpg.Mechanic.Shapes` on, a Lob SHALL show the pool's full circle in its colour from the throw until the pool is gone.

#### Scenario: Pool outline
- **WHEN** a Lob is thrown
- **THEN** a circle of the pool's radius is drawn at the landing spot during the flight and while the pool lasts

### Requirement: Ground shapes fill up during the cast
With `Arpg.Mechanic.ShapeFill` on, a ground skill's shape SHALL show its outline at once and a fill that reaches the outline when the
cast ends, never covering ground that does not hit once full.

#### Scenario: Full fill equals the hit area
- **WHEN** the fully grown fill pieces of each of the 11 shapes are compared with the hit area on a grid
- **THEN** every point is inside both or outside both

#### Scenario: Fill time
- **WHEN** a skill is cast for 3.4 seconds
- **THEN** the client is given the fill that is full after 3.4 seconds (for a time the client does not have: the next shorter one)

### Requirement: Shape strength is a live setting
The strength of outline and fill SHALL follow `Arpg.Mechanic.ShapeOutlinePct`, `ShapeFillPct`, `Arpg.Lob.ShapeOutlinePct`,
`ShapeFillPct` and `PoolFillPct` without a new client patch; 0 SHALL draw nothing.

#### Scenario: No fill
- **WHEN** `Arpg.Mechanic.ShapeFillPct` is 0 and a shape is drawn
- **THEN** only the outline is drawn

### Requirement: Shapes hit only at their own height
A ground shape or Lob pool drawn with `Arpg.Mechanic.Shapes` SHALL affect only characters within `Arpg.Mechanic.HitHeight` yards above
or below it; 0 SHALL mean any height.

#### Scenario: Above the shape
- **WHEN** a circle ends and the character is inside its outline but 8 yd higher
- **THEN** the character takes no damage

#### Scenario: Above a pool
- **WHEN** a character in a Lob pool moves 8 yd up
- **THEN** the pool's effect ends, and it comes back when the character is down again
