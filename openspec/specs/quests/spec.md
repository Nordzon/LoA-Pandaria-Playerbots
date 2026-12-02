# quests

Quest fixes for the ARPG server.

## Requirements

### Requirement: Travel quests do not depend on the ride
A quest whose only objective is to reach an NPC SHALL be completable by reaching that NPC in any way, not only by the scripted
ride (vehicle event) that normally takes the player there.

#### Scenario: Walking to the Fold
- WHEN a character with "We're Here to Do One Thing, Maybe Two..." (25945) reaches Saurboz without riding the Krom'gar Wagon
- THEN the quest can be handed in to Saurboz (manual check OWNER-CHECKS AI)
