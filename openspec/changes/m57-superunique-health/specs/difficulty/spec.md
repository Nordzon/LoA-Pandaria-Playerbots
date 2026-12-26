## ADDED Requirements

### Requirement: Superunique health slider
Each character SHALL choose Superunique health from 100% to `Arpg.Difficulty.SuperuniqueHealthMaxPct` in steps; XP, essences, items, item quality and Unique chance SHALL rise per step.

#### Scenario: 200%
- **WHEN** a Superunique made at 200% health is killed
- **THEN** kill XP and Unique chance are doubled and 4 items drop (test 95, unit test)

#### Scenario: Changed during the fight
- **WHEN** the slider changes while the Superunique is fighting or hurt
- **THEN** its health and its rewards stay as they were (test 95)

### Requirement: Movable skill warnings
The Superunique skill warnings SHALL sit near the top of the screen and SHALL be movable with `/arpgmech move`, kept over sessions.

#### Scenario: Dragged
- **WHEN** the player drags the box and logs in again
- **THEN** the warnings appear at that place (`test-arpgui-panels.py`)
