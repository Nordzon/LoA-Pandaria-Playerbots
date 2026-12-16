## ADDED Requirements

### Requirement: Named quest mobs respawn fast
Open-world creatures listed in `arpg_named_quest_mob` (1-3 open-world spawns, no NPC function, quest kill target / kill
credit / quest-only drop) SHALL respawn after `Arpg.Respawn.NamedQuestSeconds` (30) seconds, overriding the open-world
minimum `Arpg.Respawn.MinSeconds`. Other creatures and all objects SHALL keep their respawn rules.

#### Scenario: Named target
- WHEN Hogger (a named quest mob) is loaded in Elwynn Forest
- THEN its respawn delay is 30 seconds

#### Scenario: Ordinary monster
- WHEN an open-world monster that is not in the list is loaded with a 20 s spawn row
- THEN its respawn delay is 180 seconds

#### Scenario: Off
- WHEN `Arpg.Respawn.NamedQuestSeconds` is 0
- THEN named quest mobs follow the open-world minimum like every other monster
