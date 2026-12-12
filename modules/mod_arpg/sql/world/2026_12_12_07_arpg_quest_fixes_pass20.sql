-- Quest pass 20 (2026-12-12): Krasarang Landfall (Horde) mining dailies of Daxil "The Gem" Oregrind.
-- 32140 Work Order: Iron had no hand-in and 32141 Power Metal no giver: Daxil was not spawned (Wowhead pin, next to the
-- Refining Specialist). 32141 needs 7 Energized Iron Ore Chunks: the chunk object had an empty template here (TDB 12.1 values:
-- model, lock 1635 = mining-style open, loot 45801) and no spawns (Wowhead pins, z from the spawn 1-2 yd away).
DELETE FROM `creature` WHERE `guid` = 9200185;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200185, 67537, 870, 6134, 6371, 1, 1, -2052.17, 1888.54, 0.31, 3.14, 120, 0, 0);  -- Daxil "The Gem" Oregrind
UPDATE `gameobject_template` SET `displayId` = 11314, `name` = 'Energized Iron Ore Chunk', `size` = 0.2, `data0` = 1635,
  `data1` = 45801, `data2` = 30, `data3` = 1 WHERE `entry` = 216716;
DELETE FROM `gameobject_loot_template` WHERE `entry` = 45801 AND `item` = 91848;
INSERT INTO `gameobject_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(45801, 91848, -100, 'REGULAR', 0, 1, 2);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9300122 AND 9300127;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(9300122, 216716, 870, 6134, 6371, 1, 1, -2057.29, 2005.73, 16.14, 0, 0, 0, 0, 1, 60, 255, 1),
(9300123, 216716, 870, 6134, 6371, 1, 1, -2029.17, 2085.42, 17.29, 0, 0, 0, 0, 1, 60, 255, 1),
(9300124, 216716, 870, 6134, 6371, 1, 1, -2101.04, 2057.29, 2.81, 0, 0, 0, 0, 1, 60, 255, 1),
(9300125, 216716, 870, 6134, 6371, 1, 1, -1954.17, 1860.42, 30.82, 0, 0, 0, 0, 1, 60, 255, 1),
(9300126, 216716, 870, 6134, 6371, 1, 1, -2116.67, 1968.23, -1.51, 0, 0, 0, 0, 1, 60, 255, 1),
(9300127, 216716, 870, 6134, 6371, 1, 1, -1963.54, 1972.92, 9.57, 0, 0, 0, 0, 1, 60, 255, 1);
