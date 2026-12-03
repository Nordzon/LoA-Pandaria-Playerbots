# Quest stopgaps: broken rides and events we patched around

Owner 2026-12-02: "keep a log of these stitch fixes so we can think of a solution down the line."
These quests are broken in the database we inherited. The fixes below make them completable, but they are **not** the real
event: no ride, no flight, no cutscene. Add a row whenever a new stopgap goes in. Remove the row when a real script replaces it.

Real fixes (vehicles, phasing, kill credit) and how to do them: `QUEST-FIX-PLAYBOOK.md`.

Before fixing a new one, compare it with another core: `py -I modules/mod_arpg/sql/tools/tcpp_ref.py quest <id>`
(the Cataclysm Preservation Project; see q2-tcpp-import).

| Quest | Zone | What was broken | Stopgap (where) | Real fix would be | Since |
| --- | --- | --- | --- | --- | --- |
| 13628 Got Wood? | Ashenvale | Click Brutusk: credit only, the kodo ride (vehicle 33386) has no script or path | Click teleports you to Gorka, Warsong Labor Camp (`2026_11_29_00_arpg_brutusk_ride.sql`) | Kodo ride with a waypoint path | 2026-11-29 |
| 13653 Crisis at Splintertree | Ashenvale | Gorka's escort to Mor'shan Ramparts: credit only, no escort | Teleport to the hand-in (`gen_quest_rides.py`) | Escort script + path | 2026-11-29 |
| 13949 Crossroads Caravan Pickup | Northern Barrens | Caravan escort to Grol'dom Farm: credit only | Teleport to the hand-in (`gen_quest_rides.py`) | Caravan vehicle ride + path | 2026-11-29 |
| 26769 Raging River Ride | Thousand Needles | Riverboat to Nozzlepot's Outpost: credit only | Teleport to the hand-in (`gen_quest_rides.py`) | Boat ride with a path | 2026-11-29 |
| 27490 SI:7 Drop | Twilight Highlands | Squad escort to the Twilight Gate drop: credit only | Teleport to the hand-in (`gen_quest_rides.py`) | Escort script | 2026-11-29 |
| 27491 Kor'kron Drop | Twilight Highlands | Same as 27490, Horde side | Teleport to the hand-in (`gen_quest_rides.py`) | Escort script | 2026-11-29 |
| 27503 Up to the Citadel | Twilight Highlands | Kor'kron squad escort: credit only | Teleport to the hand-in (`gen_quest_rides.py`) | Escort script | 2026-11-29 |
| 25945 We're Here to Do One Thing, Maybe Two... | Stonetalon | Krom'gar wagon ride: our script (14 steps, 35 waypoints) exists but the ride never arrives, so no credit | Quest no longer needs the event: walk to Saurboz (`2026_12_02_00_arpg_quest_travel_fixes.sql`, SpecialFlags & ~2) | Find why the wagon route fails at runtime | 2026-12-02 |
| 25839 The Ultrasafe Personnel Launcher | Dun Morogh | Click gives credit and seats you, nothing launches the launcher (TCPP has no script either) | Click teleports you next to Slamp Wobblecog (`gen_quest_rides.py`, per-spawn rows) | Launch: jolt, flight path, slow fall to Frostmane Retreat | 2026-12-02 |

Rides that already work (a real flight, no stopgap): 25356 / 25478 To the Summit, 25479 / 25481 To New Thalanaar, 27376 The
Maw of Iso'rath.

Related, not a quest: the 17 Gnome Wing Commanders that floated in Stonetalon were deleted (`2026_12_02_01_arpg_loose_riders.sql`); the bombers carry their own pilots.

## Ideas for a real solution
- One generic "ride" helper in mod_arpg: per quest, a path (list of points) + a vehicle/mount display + optional slow fall,
  played on the existing click or gossip credit. One SQL table (`arpg_quest_ride`) instead of hand-written scripts.
- For rides whose script exists but fails (25945): debug the runtime cause first, it may fix several at once.
- Before writing anything: check TrinityCore master's full database (not yet downloaded) with the same compare tool.
