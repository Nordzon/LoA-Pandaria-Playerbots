## ADDED Requirements

### Requirement: Skinning never fails
With `Arpg.Gather.NoFail = 1`, a real player's skinning attempt on a corpse they may skin SHALL NOT fail with "try again";
bots SHALL keep the core's failure chance.

#### Scenario: Orange corpse
- **WHEN** a player whose skinning skill is just at a corpse's requirement skins it repeatedly
- **THEN** every attempt succeeds

#### Scenario: Switched off
- **WHEN** `Arpg.Gather.NoFail = 0` and `.arpg reload`
- **THEN** orange corpses can fail with "try again" again
