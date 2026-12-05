## ADDED Requirements

### Requirement: Short Hearthstone cooldown
After a Hearthstone cast finishes, its cooldown SHALL be `Arpg.Hearthstone.CooldownSec` seconds (default 120) on the server
and on the client's button.

#### Scenario: Hearth then wait two minutes
- WHEN a character uses the Hearthstone
- THEN it can use it again 120 seconds later
