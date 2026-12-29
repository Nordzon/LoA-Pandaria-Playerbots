# loot Specification

## Purpose
Charm Pouch and bag upgrades. Created by archiving change m23-bag-upgrades. The base charm requirements (pouch, rolls, drops)
still live in the open change m9-charms; its "Only charms in the pouch grant their lines" is superseded by the charm-slot
requirement below.

## Requirements

### Requirement: Only charms in the pouch's charm slots grant their lines
A charm SHALL grant its lines only while it sits in one of the first N slots (the charm slots) of the character's equipped
Charm Pouch, N being the pouch tier's `charm_slots`. A charm in a normal pouch slot or another bag SHALL grant nothing.
The pouch SHALL accept any item.

#### Scenario: Charm slot versus normal slot
- WHEN a tier-1 pouch (8 charm slots) holds a charm in slot 1 and another in slot 9
- THEN only the charm in slot 1 grants its lines


### Requirement: The Charm Pouch upgrades with essences
The companion SHALL upgrade the Charm Pouch through tiers 1-5 (16/22/28/33/36 slots, 8/9/10/11/12 charm slots) for the step
costs in `arpg_bag_tier`, taking Salvaged Essence. The upgrade SHALL keep the pouch's contents and SHALL be refused when the
character lacks the essences or the pouch is at the top tier.

#### Scenario: Upgrade keeps the contents
- WHEN a character with 60 essences and a tier-1 pouch holding two items upgrades the pouch
- THEN the pouch is tier 2 with 22 slots and 9 charm slots, still holds both items, and 60 essences are gone

#### Scenario: Not enough essences
- WHEN a character with 10 essences tries the tier-2 upgrade
- THEN nothing changes and the reply says how many essences are needed

### Requirement: Essence Bags are bought and upgraded with essences
The companion SHALL sell an Essence Bag (tier 1, 20 slots) and upgrade it through tiers 2-5 (24/28/32/36 slots) for the
costs in `arpg_bag_tier`, keeping its contents. Every character pays for its own; there is no level requirement.

#### Scenario: Buy and upgrade
- WHEN a character buys an Essence Bag for 25 essences and upgrades it for 50
- THEN it owns a 24-slot Essence Bag and 75 essences are gone

### Requirement: Item locks
A player SHALL be able to lock and unlock any of their items (ArpgLock addon: key binding, Alt+Right-click, `/lock`). A locked
item SHALL NOT be sold, destroyed, disenchanted, salvaged, mailed, auctioned or traded, and SHALL still be equipped, moved,
socketed, enchanted and imbued. The lock follows the item wherever it is moved or worn (`Arpg.ItemLock.Enabled`).

#### Scenario: Locked item is protected
- **WHEN** a player locks an affixed item in the bags
- **THEN** it is not tradeable (mail, auction, trade), Salvage skips it and Disenchant refuses it (GM 90)

#### Scenario: Unlock
- **WHEN** the player toggles the lock again
- **THEN** the item is tradeable, salvageable and disenchantable again (GM 90)

#### Scenario: Worn item
- **WHEN** a worn item is locked
- **THEN** the lock list reports it at its worn position for the addon's padlock (GM 90)

### Requirement: Loot filter dismantles
A loot filter rule with the action `dismantle` SHALL take a matching item out of the loot and give the character the Salvaged Essence the companion's Salvage would give for it. It SHALL NOT match items that can't be salvaged; quest items and Uniques SHALL stay protected.

#### Scenario: A green with affixes
- **WHEN** the first matching rule is `quality<=3 gear=1 -> dismantle` and a green with affixes drops
- **THEN** the item is gone from the loot and its essences are in the bags (or the mail when the bags are full)

#### Scenario: An item without affixes
- **WHEN** a grey item drops and the next rule is `quality<=0 -> sell`
- **THEN** the dismantle rule is skipped and the item is sold

#### Scenario: Choosing it in the addon
- **WHEN** the player opens "New rule..." and cycles "Then"
- **THEN** "dismantle (essences)" can be chosen and the added rule reads "dismantle" in the list

### Requirement: Upgraded bags show their new slots
A bag upgrade SHALL give the player a new bag object with the contents, their positions and the item lock of the old one.
#### Scenario: Contents and lock
- WHEN a bag with items and an item lock is upgraded
- THEN every item is in the same slot of the upgraded bag, and the upgraded bag is locked
#### Scenario: New slots (manual, real client)
- WHEN a bag is upgraded
- THEN the client shows the new slots without a relog
