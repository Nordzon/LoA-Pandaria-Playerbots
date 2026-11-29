## ADDED Requirements
### Requirement: Quest rides reach the destination
A listed ride/escort quest whose script only gives credit SHALL also move the player: along the quest's taxi path when one
exists, else by teleport next to the hand-in NPC. NPCs that already fly or teleport the player SHALL be left unchanged.

#### Scenario: Crisis at Splintertree
- WHEN the player tells Gorka at the Warsong Labor Camp they are ready
- THEN the player gets the credit and stands next to Kadrak at Mor'shan Ramparts (manual check, OWNER-CHECKS O)
