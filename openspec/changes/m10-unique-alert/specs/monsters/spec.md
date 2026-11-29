## ADDED Requirements
### Requirement: Unique alert
When a live Superunique first comes within `Arpg.Superunique.AlertRange` yards of a real player, and when a Treasure Goblin
spawns for its owner, the server SHALL send that player one hidden `ARPGU|kind|name|x|y|yards|area` line, and ArpgUI SHALL
show a banner, play a sound, print the coordinates and offer a target button.

#### Scenario: Superunique next to the player
- WHEN a Superunique is spawned next to Arpgtest
- THEN Arpgtest's events show "unique alert kind=superunique" within a few seconds (GM test 31)

#### Scenario: Goblin
- WHEN a Treasure Goblin spawns for Arpgtest
- THEN the events show "unique alert kind=goblin" (GM test 60)
