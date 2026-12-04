## ADDED Requirements

### Requirement: Short Hearthstone cooldown
After a Hearthstone cast finishes, its cooldown SHALL be `Arpg.Hearthstone.CooldownSec` seconds (default 60) on the server
and on the client's button.

#### Scenario: Hearth then wait a minute
- WHEN a character uses the Hearthstone
- THEN it can use it again 60 seconds later
