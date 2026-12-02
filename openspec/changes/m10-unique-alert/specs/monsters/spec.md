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

### Requirement: Alert queue box options
ArpgUI's "ArpgUI Alerts" options SHALL let the player choose whether the newest queue row is at the top or the bottom, the
box size (text and box scale together), how many rows show at once (1-20), and SHALL let the player unlock the box, drag it
by its title line and lock it again; the choices and the position SHALL survive a /reload.

#### Scenario: Move and resize the queue (manual check, OWNER-CHECKS AM)
- WHEN the player unlocks the box, drags it, sets Size 150%, Lines 3 and "Newest at the top", and types /reload
- THEN the box is where it was dropped, larger, shows at most 3 rows with the newest on top

