## ADDED Requirements
### Requirement: A standstill does not stop the server
The following companion SHALL NOT run below normal running speed, and the server SHALL NOT start a movement path for a unit that is too slow to move.
#### Scenario: Player slowed to zero
- WHEN a player with the companion out is slowed by 100% and moved away
- THEN the companion walks to them at normal speed and the server keeps running
