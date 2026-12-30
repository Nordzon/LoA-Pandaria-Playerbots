## ADDED Requirements
### Requirement: Rogue with a shield
For a rogue with a shield the main weapon SHALL stand in for the missing off-hand weapon at off-hand damage, each part with its own setting. Other classes and rogues with two weapons SHALL NOT change.

#### Scenario: Off-hand halves and Shiv
- **WHEN** a rogue with a shield uses Mutilate, Killing Spree or Shiv
- **THEN** the off-hand hit lands with off-hand damage (GM 93d)

#### Scenario: Shield strike
- **WHEN** a main-hand auto attack lands
- **THEN** at the configured chance an off-hand hit follows, which can apply poisons and trigger Combat Potency (GM 93d)

#### Scenario: Shield off or another class
- **WHEN** the shield is taken off, or the character's class is not in the class mask
- **THEN** nothing stands in for the off hand (GM 93d)
