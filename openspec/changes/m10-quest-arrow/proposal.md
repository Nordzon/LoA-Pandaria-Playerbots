# m10-quest-arrow: yellow arrow to the focused quest

## Why
Owner 2026-12-02: the world map shades quest objective areas, but nothing guides you there. Wanted: a retail-style guide,
a TomTom-like arrow that follows the quest you focus, without taking over TomTom's arrow (used for Superunique alerts).

## What
ArpgUI `QuestArrow.lua` (client add-on only, no server change):
- A second, **yellow** arrow that points to the **focused quest** (the one clicked in the objectives tracker, client
  "super-tracked" quest): the objective area's map marker while objectives are open, the hand-in NPC when it is complete
  (the client moves the marker). Shows the quest name and the distance; "here" inside the arrival distance.
- Switches when the focus changes, an objective finishes, or you change zone. One target only; TomTom's arrow and
  waypoints are not touched.
- Options (panel "ArpgUI Quest Arrow", `/arpgquest`): arrow on/off, minimap pin on/off, hide in combat, lock position,
  arrival distance, reset position. Dragged position and options are saved account-wide (`ArpgUIAccountDB`).
- Needs TomTom (its Astrolabe map library gives cross-zone distances and minimap placement; its arrow image is reused,
  tinted yellow). Without TomTom the feature says so once and stays off.

## Out of scope
Nearest-objective mode (owner: focus quest only); markers for individual mobs (the game data has objective areas only);
quests without map data (~2,000 of 18,028) get no arrow.
