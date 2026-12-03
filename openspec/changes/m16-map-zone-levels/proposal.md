# m16-map-zone-levels: our zone level ranges on the world map

## Why
Owner 2026-12-03: "Can we somehow edit the world map to show that the zones have different min/max levels?" The stock map
shows Blizzard's ranges from WorldMapArea.dbc (Elwynn 1-10, Westfall 10-15), not ours: `arpg_zone_level` (Westfall 10-18)
and the scaling cap (monsters in a zone scale to at most zone max + `Arpg.Scale.ZoneCapAbove`).

## Scope (client add-on only; no server or client-patch change)
- `build-client-patch.py --addon-data` writes `ArpgUI/ZoneLevelData.lua`: zone ranges by map file name, cap, and label
  spots on each continent map (zone centre from WorldMapArea bounds). Also run by the full patch build.
- `ArpgUI/ZoneLevels.lua`: hover text "Westfall (10-18, up to 33)" / "(scales with you)" for uncapped zones; range labels on
  continent maps (`/arpgmap labels` toggles, account-wide); a zone map shows "Level 10-18, up to 33" at the bottom.
  Colours as Blizzard's (difficulty vs the player's level).
- Not covered: zones shown on another map's continent (Eversong, Azuremyst...) get hover text but no continent label.
