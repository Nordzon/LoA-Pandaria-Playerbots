## ADDED Requirements
### Requirement: Mounting in combat
A player SHALL be able to summon a mount in combat; the cast's normal interrupts SHALL apply. In dungeons and raids this SHALL hold for ground-only mounts, in battlegrounds for none.
#### Scenario: Open world
- WHEN a player in combat casts a ground or flying mount and is not hit
- THEN they are mounted after the cast
#### Scenario: Hit
- WHEN a monster hits the player during the cast
- THEN the cast is cancelled
#### Scenario: Dungeon
- WHEN a player in combat in a dungeon casts a flying mount
- THEN it is refused, while a ground mount works
