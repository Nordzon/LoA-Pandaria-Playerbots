# companion Specification

## Purpose
TBD - created by archiving change m2b-mount-shop. Update Purpose after archive.

## Requirements

### Requirement: Reputation mounts for gold
The companion's dialogue SHALL sell every reputation mount in `arpg_mount_shop` that the character doesn't know, for
`Arpg.MountShop.Price` gold (or the row's own price), teaching the mount without any reputation requirement.

#### Scenario: Buy a mount
- WHEN a character with 6000 gold buys the Swift Violet Ram
- THEN 5000 gold is taken, the mount spell is learned, and the Ram is no longer listed

#### Scenario: Not enough gold
- WHEN a character with 100 gold tries to buy it
- THEN the purchase is refused and nothing changes

### Requirement: Loot companion returns beside the player after looting
After emptying its last queued corpse the loot companion SHALL walk back to its spot beside the player and follow again, so
it does not stay on a corpse the player still has to loot (quest drops).

#### Scenario: Back after looting
- WHEN the companion has looted the last of three corpses
- THEN the event "lootpet returns" is recorded and three seconds later `.arpg lootpet info` shows dist=0..4 (GM test 34)

### Requirement: Loot companion queues every corpse the player may loot
The loot companion SHALL queue not only the player's own killing blows but every corpse within `Arpg.LootPet.ScanRadius`
yards (checked every 2 s) that the player may loot, such as kills by a Warlock's demon or a party member. It SHALL visit each
corpse once, and SHALL leave alone corpses already lying around when it is switched on or the player logs in. If it is
re-summoned on the way to a corpse, that corpse SHALL stay first in its queue.

#### Scenario: Kill by someone else
- WHEN two creatures with the player as loot owner die without the player's killing blow
- THEN the event "lootpet queued corpse=... (scan)" is recorded and both corpses are looted (GM test 34)
