## ADDED Requirements

### Requirement: Fast profession crafting
A profession spell that makes or changes items (listed under a primary or secondary profession) SHALL cast in
`Arpg.Craft.CastMs` milliseconds when its own cast time is longer; -1 SHALL keep the normal cast times. Other spells SHALL keep
their cast time.

#### Scenario: smelting
- WHEN a character casts Smelt Copper (1.5 s) with Arpg.Craft.CastMs 50
- THEN the cast takes 50 ms

#### Scenario: not a profession spell
- WHEN a character casts Frostbolt or Hearthstone
- THEN the cast time is unchanged

#### Scenario: switched off
- WHEN Arpg.Craft.CastMs is -1
- THEN Smelt Copper takes 1.5 s again
