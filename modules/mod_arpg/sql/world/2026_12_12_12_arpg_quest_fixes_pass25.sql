-- Quest pass 25 (2026-12-12): 32318 Regeneration Takes Time (Horde campaign) needs 10 Sturdy Needles from Summit Sprites /
-- Sinister Needles, which were not spawned. Wowhead pins (Jade Forest / Kun-Lai mountains), no spawn near them, so z = the
-- measured ground at each pin; they wander 5 yd. Needle = quest drop.
DELETE FROM `creature` WHERE `guid` BETWEEN 9200189 AND 9200198;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200189, 68026, 870, 5785, 5785, 1, 1, 1855.57, -42.35, 628.85, 0, 60, 5, 1),
(9200190, 68027, 870, 5785, 5785, 1, 1, 1743.87, -70.28, 683.22, 0, 60, 5, 1),
(9200191, 68026, 870, 5785, 5785, 1, 1, 1688.02, -182.02, 641.88, 0, 60, 5, 1),
(9200192, 68027, 870, 5841, 6062, 1, 1, 1854.78, 83.25, 617.70, 0, 60, 5, 1),
(9200193, 68026, 870, 5841, 6062, 1, 1, 1729.59, 70.73, 708.55, 0, 60, 5, 1),
(9200194, 68027, 870, 5841, 6062, 1, 1, 1838.09, 33.18, 639.16, 0, 60, 5, 1),
(9200195, 68026, 870, 5841, 6062, 1, 1, 1771.32, 8.15, 619.04, 0, 60, 5, 1),
(9200196, 68027, 870, 5841, 6062, 1, 1, 1888.16, -4.37, 557.02, 0, 60, 5, 1),
(9200197, 68026, 870, 5841, 6062, 1, 1, 1804.70, -16.88, 598.65, 0, 60, 5, 1),
(9200198, 68027, 870, 5785, 5785, 1, 1, 1539.09, -377.55, 573.71, 0, 60, 5, 1);
UPDATE `creature_template` SET `lootid` = `entry` WHERE `entry` IN (68026, 68027) AND `lootid` = 0;
DELETE FROM `creature_loot_template` WHERE `item` = 92499 AND `entry` IN (68026, 68027);
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(68026, 92499, -60, 'REGULAR', 0, 1, 2),  -- Summit Sprite: Sturdy Needle
(68027, 92499, -60, 'REGULAR', 0, 1, 2);  -- Sinister Needle: Sturdy Needle
