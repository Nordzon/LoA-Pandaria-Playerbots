## ADDED Requirements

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
