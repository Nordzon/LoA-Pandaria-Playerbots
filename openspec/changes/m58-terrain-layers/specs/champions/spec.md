## MODIFIED Requirements

### Requirement: Shapes hit only at their own height
A ground shape or Lob pool drawn with `Arpg.Mechanic.Shapes` SHALL be drawn in as many slices as the ground under it needs, at most
`Arpg.Mechanic.LayersUp` above and `LayersDown` below its middle, and SHALL affect only characters inside its outline who stand on ground
at a painted height, at most `Arpg.Mechanic.HitHeight` yards above that ground (0 = any height).

#### Scenario: Flat ground
- **WHEN** a circle is drawn on flat ground
- **THEN** it is drawn once (test 99d)

#### Scenario: Up the slope
- **WHEN** a circle ends and the character stands 6 yd uphill inside its outline, about 4 yd higher than its middle
- **THEN** the character is hit (test 99d)

#### Scenario: Above the ground
- **WHEN** a circle ends and the character is inside its outline but 8 yd above the ground
- **THEN** the character takes no damage (tests 99, 99d)

#### Scenario: Above a pool
- **WHEN** a character in a Lob pool moves 8 yd up
- **THEN** the pool's effect ends, and it comes back when the character is down again

#### Scenario: Below a bridge
- **WHEN** a shape lies on a bridge with the ground more than 4.5 yd below
- **THEN** no slice is added for the ground below (unit test `heightlayers_bridge_and_wall`)
