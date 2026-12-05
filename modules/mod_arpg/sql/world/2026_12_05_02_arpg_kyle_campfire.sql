-- Quest 11129 "Kyle's Gone Missing!" (owner 2026-12-05): Kyle the Frenzied (spawn 261751) was nearly never visible at
-- Bloodhoof. Owner: spawn him at the Tribal Fire on the east side of the village and let him run a small circle around it.
-- 8 waypoints, radius 4 yd around the fire (-2240.5, -401.0), heights from the navmesh. The script fix (he goes back to his
-- path after being fed) is in zone_mulgore.cpp. Idempotent.
UPDATE `creature` SET `position_x` = -2236.5, `position_y` = -401.0, `position_z` = -9.29, `MovementType` = 2, `wander_distance` = 0 WHERE `guid` = 261751;
UPDATE `creature_addon` SET `path_id` = 261751 WHERE `guid` = 261751;
DELETE FROM `waypoint_data` WHERE `id` = 261751;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_flag`, `action`, `action_chance`, `wpguid`) VALUES
(261751, 1, -2236.5, -401.0, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 2, -2237.67, -398.17, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 3, -2240.5, -397.0, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 4, -2243.33, -398.17, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 5, -2244.5, -401.0, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 6, -2243.33, -403.83, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 7, -2240.5, -405.0, -9.29, 0, 0, 1, 0, 100, 0),
(261751, 8, -2237.67, -403.83, -9.29, 0, 0, 1, 0, 100, 0);
