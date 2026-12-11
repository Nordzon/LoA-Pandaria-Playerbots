## ADDED Requirements

### Requirement: Text size
ArpgUI SHALL let the player set the quest text size and the general text size as a percent of the game's own (70-200), keep
it account-wide across logouts and apply it at login, without changing UI Scale.

#### Scenario: bigger quest text
- WHEN the player types /fonts quest 140 and opens the quest log
- THEN the quest text is 40% larger, and still after a relog (manual check: OWNER-CHECKS CC)
