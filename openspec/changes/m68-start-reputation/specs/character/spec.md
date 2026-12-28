## ADDED Requirements

### Requirement: Own-side factions start at Neutral
At login the server SHALL raise a real player's Unfriendly standing with the factions in `Arpg.Reputation.StartNeutral` to Neutral.

#### Scenario: Unfriendly town
- **WHEN** a character who is Unfriendly with a listed faction logs in
- **THEN** the standing is Neutral and its quest givers talk

#### Scenario: Others untouched
- **WHEN** the character is Hostile to a listed faction, or Neutral or better
- **THEN** the standing does not change
