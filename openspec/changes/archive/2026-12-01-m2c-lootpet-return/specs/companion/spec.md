## ADDED Requirements

### Requirement: Loot companion returns beside the player after looting
After emptying its last queued corpse the loot companion SHALL walk back to its spot beside the player and follow again, so
it does not stay on a corpse the player still has to loot (quest drops).

#### Scenario: Back after looting
- WHEN the companion has looted the last of three corpses
- THEN the event "lootpet returns" is recorded and three seconds later `.arpg lootpet info` shows dist=0..4 (GM test 34)
