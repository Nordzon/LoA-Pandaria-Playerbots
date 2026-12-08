## ADDED Requirements

### Requirement: Flight paths of lower zones come with a new one
When a character learns a flight path, it SHALL also learn every flight path of its faction on the same continent whose
zone's minimum level is lower than the minimum level of the new path's zone (`Arpg.Taxi.CatchUp` = 1).

#### Scenario: First flight path in a level-30 zone
- WHEN a character learns the flight path of a zone starting at level 30
- THEN it also knows all its faction's flight paths on that continent in zones starting below level 30
- AND it does not learn paths in zones starting at level 30 or higher

#### Scenario: Older character logs in
- WHEN a character that knows a flight path in a level-30 zone logs in
- THEN the lower-zone paths are added the same way
