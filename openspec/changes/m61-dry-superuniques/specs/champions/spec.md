## ADDED Requirements

### Requirement: Superuniques stay out of the water
A Superunique SHALL appear and roam at least `Arpg.Superunique.WaterDistance` yards from water; 0 switches the rule off.

#### Scenario: Lair in the water
- **WHEN** all points of a Zangarmarsh rare are in or next to water
- **THEN** its Superunique appears on dry ground nearby (test 69b)
