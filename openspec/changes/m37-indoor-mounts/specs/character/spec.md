## ADDED Requirements

### Requirement: Ground mounts indoors
With `Arpg.Mount.IndoorGround` on, ground-only mounts (no flying capability) SHALL be usable indoors and in dungeon and
raid maps; flying and ground/flying mounts SHALL keep the outdoors-only rule.

#### Scenario: Horse in a cave
- WHEN a character summons a ground-only mount (e.g. Brown Horse, 458) indoors
- THEN the cast is not refused with "only outdoors" and the mount stays when moving indoors

#### Scenario: Gryphon stays outside
- WHEN a character summons a flying mount (e.g. Golden Gryphon, 32235) indoors
- THEN it is refused as before

#### Scenario: Dungeon allows mounts
- WHEN a character enters a dungeon or raid map
- THEN the map allows mounting (`instance_template.allowMount` = 1)

#### Scenario: Off restores
- WHEN `Arpg.Mount.IndoorGround` is set to 0 and `.arpg reload` runs
- THEN the ground mounts are outdoors-only again
