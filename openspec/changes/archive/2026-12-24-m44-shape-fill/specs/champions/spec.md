## ADDED Requirements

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
