## ADDED Requirements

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
