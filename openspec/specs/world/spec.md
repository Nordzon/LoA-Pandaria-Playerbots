# world

World fixes (core and data) for the ARPG server.

## Requirements
### Requirement: A finished or abandoned cutscene gives the player's view back
The server SHALL stop using a cutscene camera as the player's viewpoint when the cutscene ends, when another cutscene starts,
or at the latest 10 seconds after the cutscene's length, so attacks and ranges work from the character's own position.

#### Scenario: Diagnostic after a cutscene
- WHEN `.arpg test unitstate <char>` runs for a character not in a cutscene
- THEN it shows `on_cinematic=0 viewpoint=self`, and `fix` ends any cutscene still running (GM test 16)

### Requirement: Superuniques spawn on reachable ground
A Superunique placed in a square SHALL only take the position of a monster standing on the ground (within 4 yards of the
ground height, not flying).

#### Scenario: Mid-air rider nearby
- WHEN the only monster in a square hangs in mid-air
- THEN no Superunique is placed at its position (manual check OWNER-CHECKS AJ)
