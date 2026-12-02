# quests

Quest fixes for the ARPG server.

## Requirements

### Requirement: Travel quests do not depend on the ride
A quest whose only objective is to reach an NPC SHALL be completable by reaching that NPC in any way, not only by the scripted
ride (vehicle event) that normally takes the player there.

#### Scenario: Walking to the Fold
- WHEN a character with "We're Here to Do One Thing, Maybe Two..." (25945) reaches Saurboz without riding the Krom'gar Wagon
- THEN the quest can be handed in to Saurboz (manual check OWNER-CHECKS AI)

### Requirement: Quest arrow for the focused quest
The ArpgUI add-on SHALL show a yellow arrow, separate from TomTom's arrow, pointing to the map marker of the focused
(super-tracked) quest: the objective area while objectives are open and the hand-in point when the quest is complete. It
SHALL follow focus changes, completed objectives and zone changes, and offer options to turn the arrow and a minimap pin off
separately, to hide the arrow in combat, and to lock it; its dragged position SHALL be kept across sessions.

#### Scenario: Following the focused quest
- WHEN the player clicks a quest in the objectives tracker and then another one
- THEN the yellow arrow points to the first quest's marker, then switches to the second's; TomTom's arrow is unchanged
  (manual check OWNER-CHECKS AK)

#### Scenario: Hand-in
- WHEN the focused quest's objectives are all done
- THEN the arrow reads "Turn in: <quest>" and points to the hand-in marker (manual check OWNER-CHECKS AK)

#### Scenario: Options and position
- WHEN the minimap pin is switched off, "hide in combat" is on and the arrow was dragged elsewhere
- THEN no minimap pin shows, the arrow hides while in combat and returns after, and after a relog it is where it was dragged
  (manual check OWNER-CHECKS AK)
