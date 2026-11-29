# m10-unique-alert

## Why
Owner 2026-11-29: "not all uniques are found by the _NPCScan addon". _NPCScan 5.4.8 detects a monster by it appearing in the
client's creature cache (tooltip trick); after the first sighting the cache always has it, and add-ons cannot clear it.
Owner: "go for it, I'll be shipping a copy of the client anyway".

## Scope
Server (`Arpg.Superunique.AlertRange`, 100 yd): the first time a live Superunique is within range of a real player, and when
a Treasure Goblin spawns for its owner, a hidden system line `ARPGU|kind|name|x|y|yards|area` (map coordinates via
Map2ZoneCoordinates). ArpgUI `UniqueAlert.lua`: raid-warning banner + sound, chat line with coordinates, TomTom arrow,
click-to-target button (out of combat); `/arpgalert [sound|tomtom]`.
