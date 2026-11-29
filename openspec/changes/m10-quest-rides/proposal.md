# m10-quest-rides

## Why
Owner 2026-11-29: Brutusk ("did not put me on the Kodo") and Gorka ("same bug ... review for other quests that need to spawn
vehicles and think about a real fix"). Some quests' rides/escorts were cut down to "click or talk -> instant credit".

## Scope
`sql/tools/gen_quest_rides.py`: from a sweep (click/gossip credit, hand-in >= 150 yd away, ride-like quest text; 70 found,
19 ride-like, reviewed by hand) the listed quests get, on the credit event, a real flight when a quest taxi path matches
(none needed: the flight quests already had linked taxi actions) or a teleport next to the hand-in NPC. NPCs whose scripts
already fly/teleport are skipped. Result: 6 teleports (13653, 13949, 26769, 27490, 27491, 27503) + Brutusk (13628, earlier).

## Out of scope
Rebuilding walking routes of ground rides (not in the data); quests that are not rides (kill / find / talk objectives).
