# gather-map

Our server's gathering spawns shown in GatherMate2 via the ArpgGatherData client addon.

## Requirements

### Requirement: Gather map data leaves out holiday-only spawns
The ArpgGatherData addon SHALL NOT add node spawns that belong to a game event (holiday) to GatherMate2, and SHALL delete
such spawns that an earlier data version added.

#### Scenario: Noblegarden eggs gone from the minimap
- WHEN the player logs in with the new data version after an older one had imported Brightly Colored Eggs
- THEN GatherMate2 no longer shows Brightly Colored Eggs, while ore, herbs, fishing pools and permanent treasure stay
