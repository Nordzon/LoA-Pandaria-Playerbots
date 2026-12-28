## ADDED Requirements

### Requirement: Breaking down catalysts
The companion SHALL break a Greater Catalyst into Lesser and a Grand Catalyst into Greater ones at the configured rate, all or nothing.

#### Scenario: Greater into Lesser
- **WHEN** a player breaks down 2 Greater Catalysts at rate 3
- **THEN** 2 Greater leave the bags and 6 Lesser are added

#### Scenario: Not enough
- **WHEN** a player asks for more than they carry, or for a Lesser Catalyst, or the rate is 0
- **THEN** nothing is taken and the reason is given
