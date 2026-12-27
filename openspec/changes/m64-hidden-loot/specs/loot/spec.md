## ADDED Requirements

### Requirement: Corpses with only hidden drops close
A creature corpse SHALL stop being lootable once no player who may loot it would see anything in its loot window.

#### Scenario: Used quest starter
- **WHEN** a character who already has the quest kills a creature that always drops its quest starter and loots everything shown
- **THEN** the corpse is no longer lootable and the starter is not in the bags (test 34b)

#### Scenario: Something visible is left
- **WHEN** the character closes the window without taking a drop it shows
- **THEN** the corpse stays lootable (test 34b)

#### Scenario: Companion
- **WHEN** the loot companion empties such a corpse
- **THEN** it leaves the hidden drop and the corpse closes (test 34b)
