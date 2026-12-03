## ADDED Requirements

### Requirement: Zone level ranges on the world map
The ArpgUI world map SHALL show each zone's range from `arpg_zone_level` and the highest level its monsters scale to
(zone max + `Arpg.Scale.ZoneCapAbove`) instead of Blizzard's stock range, coloured by the player's level; zones without a
cap SHALL read "scales with you". Continent maps SHALL show every zone's range at the zone (toggle `/arpgmap labels`).

#### Scenario: Hover a zone
- **WHEN** the player hovers Westfall on the Eastern Kingdoms map
- **THEN** the label reads "Westfall (10-18, up to 33)"

#### Scenario: Continent labels
- **WHEN** the player opens the Eastern Kingdoms map with labels on
- **THEN** each capped zone shows its range (Elwynn "3-10") and capitals show none

#### Scenario: Zone map
- **WHEN** the player opens the Westfall map
- **THEN** the bottom of the map reads "Level 10-18, up to 33"
