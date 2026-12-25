# m46-quest-drop-floor: quest items drop at least 30%

## Why (owner 2026-12-25)
Bonechewer Blood (quest 10450, 12 needed) drops at 20%: "this is just wasting people's time. Min 30% seems good."

## Scope
SQL `2026_12_25_00_arpg_quest_drop_floor.sql`: quest-only drops from 1% up to 30% go to 30% in the creature, gameobject, item and
pickpocketing loot tables (1412 + 32 + 1 + 1 rows, 491 items). Stock chances are kept in `arpg_quest_drop_floor` (undo in the file).
Left alone: rows under 1% (stray drops on unrelated creatures), grouped rows, gems, archaeology keystones, fishing, and
quest-class items that drop without the quest (positive chance).

## Going live
Needs a restart. `.reload creature_loot_template` also reloads all conditions: `ConditionMgr::Clean` deletes them while `LootItem`s
on existing corpses still hold the pointers, so with bots on it can crash.