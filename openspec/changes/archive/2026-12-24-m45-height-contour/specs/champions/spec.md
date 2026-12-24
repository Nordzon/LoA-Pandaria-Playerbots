## ADDED Requirements

### Requirement: A line marks where a shape ends because of the height
With `Arpg.Mechanic.Contour` on, a ground shape (and with `Arpg.Lob.Contour` a Lob pool) SHALL draw a line in its colour where the ground
inside it rises or drops past `Arpg.Mechanic.HitHeight`, with at most `Arpg.Mechanic.ContourMaxPieces` pieces.

#### Scenario: Slope
- **WHEN** a circle lies on a slope that passes the height limit 5 yd up and 5 yd down
- **THEN** one line runs across the circle at each of the two places, from edge to edge

#### Scenario: Flat ground
- **WHEN** the ground stays within the height limit
- **THEN** no line is drawn

#### Scenario: Wall or ledge
- **WHEN** the ground jumps at once past the limit
- **THEN** no line is drawn there

#### Scenario: Switched off
- **WHEN** `Arpg.Mechanic.Contour` is 0
- **THEN** no line is drawn and the shape itself is unchanged
