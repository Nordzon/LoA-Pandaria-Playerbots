## ADDED Requirements

### Requirement: Uniques fit the class
A Unique from a monster, boss or craft SHALL be one the player's class can use (`arpg_unique_rule`: class and weapon masks), and body
armour SHALL be of the type that class wears at its level.
#### Scenario: Warrior drops
- **WHEN** 400 monster Uniques are drawn for a Warrior
- **THEN** none is a wand, a bow, healer or pet gear, and every body armour base is plate at level 40 or above (27b-unique-batch)

### Requirement: Twenty more Uniques
The world SHALL have Uniques 7-26 with their powers from `arpg_unique_power`, `_tier` and `_extra`.
#### Scenario: On cast
- **WHEN** a caster wearing Emberfall Spire finishes a harmful spell and the chance roll succeeds
- **THEN** a marked circle appears at the target and 1.5 s later enemies inside take the damage; one roll per cast
#### Scenario: Hit, struck, block, kill
- **WHEN** the matching event happens and the roll succeeds
- **THEN** the power fires and is recorded (27b-unique-batch)
#### Scenario: Dodge
- **WHEN** a player with Cloak of the Near Miss stood in a marked area and is outside when it lands
- **THEN** they deal more damage for 6 seconds
#### Scenario: Killing blow
- **WHEN** a hit would kill a player wearing Locket of the Last Breath and its cooldown is over
- **THEN** they stay at 1 health with a shield (manual check: test tools never kill their character)
