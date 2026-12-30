## ADDED Requirements
### Requirement: Jackpot drops
Any monster killed SHALL have an `Arpg.Jackpot.ChancePct` % chance to drop one more blue, purple or Unique item.
#### Scenario: Ordinary monster
- WHEN a real player, his pet or a bot of his party kills a monster and wins the roll
- THEN the player gets the item with affixes and a chat line says so
#### Scenario: Critter
- WHEN a critter dies
- THEN there is no jackpot
#### Scenario: Group
- WHEN several real players are near the kill
- THEN each of them rolls for their own item
