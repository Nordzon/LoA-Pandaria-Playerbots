## ADDED Requirements

### Requirement: Loot companion queues every corpse the player may loot
The loot companion SHALL queue not only the player's own killing blows but every corpse within `Arpg.LootPet.ScanRadius`
yards (checked every 2 s) that the player may loot, such as kills by a Warlock's demon or a party member. It SHALL visit each
corpse once, and SHALL leave alone corpses already lying around when it is switched on or the player logs in. If it is
re-summoned on the way to a corpse, that corpse SHALL stay first in its queue.

#### Scenario: Kill by someone else
- WHEN two creatures with the player as loot owner die without the player's killing blow
- THEN the event "lootpet queued corpse=... (scan)" is recorded and both corpses are looted (GM test 34)
