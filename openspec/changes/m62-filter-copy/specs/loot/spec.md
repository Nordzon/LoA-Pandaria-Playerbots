## ADDED Requirements

### Requirement: Copy the loot filter of another character
A player SHALL be able to replace their loot filter with the saved rules of another character, order and on/off state included.

#### Scenario: Copy by name
- **WHEN** a player copies from a character with saved rules, on any account
- **THEN** both have the same rules and the source is unchanged (test 33)

#### Scenario: Nothing to copy
- **WHEN** the name is unknown, the player's own, or has no saved rules
- **THEN** the player gets a message and keeps the current rules (test 33)
