-- Quest pass 19 (2026-12-12): kill / use targets that were not spawned at all (Krasarang Landfall dailies, Kun-Lai Korune
-- ruins, Northern Barrens De-Subjugation). Spots: Wowhead map pins, z = the measured height that matches a spawn within 12 yd
-- (pins over water / cliff edges dropped). Hand guid ranges: creature 9200138-9200184, gameobject 9300115-9300121.
DELETE FROM `creature` WHERE `guid` BETWEEN 9200138 AND 9200184;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200138, 67602, 870, 6134, 6369, 1, 1, -910.42, -820.83, 6.26, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200139, 67602, 870, 6134, 6369, 1, 1, -960.42, -792.71, 3.12, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200140, 67602, 870, 6134, 6369, 1, 1, -1035.42, -764.58, 3.01, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200141, 67602, 870, 6134, 6369, 1, 1, -910.42, -848.96, 6.82, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200142, 67602, 870, 0, 0, 1, 1, -872.92, -830.21, 5.30, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200143, 67602, 870, 6134, 6369, 1, 1, -816.67, -923.96, 15.76, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200144, 67602, 870, 6134, 6369, 1, 1, -1097.92, -680.21, 6.37, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200145, 67602, 870, 6134, 6369, 1, 1, -872.92, -820.83, 5.90, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200146, 67602, 870, 6134, 6369, 1, 1, -904.17, -820.83, 5.98, 0, 60, 0, 0),  -- 32148 Attack! Move!: Dominance Shaman
(9200147, 67756, 870, 6134, 6369, 1, 1, -1010.42, -736.46, 6.41, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200148, 67756, 870, 6134, 6369, 1, 1, -1022.92, -727.08, 7.49, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200149, 67756, 870, 6134, 6369, 1, 1, -1066.67, -717.71, 7.09, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200150, 67756, 870, 6134, 6369, 1, 1, -1035.42, -680.21, 7.14, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200151, 67756, 870, 6134, 6369, 1, 1, -1091.67, -670.83, 6.89, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200152, 67756, 870, 6134, 6369, 1, 1, -1035.42, -764.58, 3.01, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200153, 67756, 870, 6134, 6369, 1, 1, -1010.42, -633.33, 13.53, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200154, 67756, 870, 6134, 6369, 1, 1, -1097.92, -670.83, 7.35, 0, 60, 0, 0),  -- 32150 Supply Block: Domination Point Supply Cart
(9200155, 68041, 1, 6453, 4866, 1, 1, -1271.58, -5546.52, 20.96, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200156, 68041, 1, 6453, 4866, 1, 1, -1319.75, -5510.39, 15.02, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200157, 68041, 1, 6453, 4865, 1, 1, -1074.10, -5521.23, 14.51, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200158, 68041, 1, 6453, 4866, 1, 1, -1319.75, -5604.32, 20.74, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200159, 68041, 1, 6453, 4866, 1, 1, -1269.17, -5550.13, 20.89, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200160, 68041, 1, 6453, 4865, 1, 1, -1143.94, -5427.30, 12.37, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200161, 68041, 1, 6453, 4865, 1, 1, -1103.00, -5528.45, 12.11, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200162, 68041, 1, 6453, 4875, 1, 1, -1103.00, -5333.38, 15.17, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200163, 68041, 1, 6453, 4866, 1, 1, -1264.36, -5553.74, 21.02, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200164, 68041, 1, 6453, 4865, 1, 1, -1129.49, -5528.45, 12.01, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Overseer
(9200165, 68044, 1, 6453, 4866, 1, 1, -1271.58, -5546.52, 20.96, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200166, 68044, 1, 6453, 4875, 1, 1, -1001.85, -5611.54, 14.47, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200167, 68044, 1, 6453, 4866, 1, 1, -1269.17, -5550.13, 20.89, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200168, 68044, 1, 6453, 4865, 1, 1, -1143.94, -5427.30, 12.37, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200169, 68044, 1, 6453, 4875, 1, 1, -1103.00, -5333.38, 15.17, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200170, 68044, 1, 6453, 4865, 1, 1, -1189.70, -5514.00, 12.00, 0, 60, 0, 0),  -- 32372 De-Subjugation: Kor'kron Subjugator
(9200171, 68410, 870, 5841, 6201, 1, 1, 3682.52, 1522.67, 782.45, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200172, 68410, 870, 5841, 6198, 1, 1, 3607.40, 1309.88, 748.42, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200173, 68410, 870, 5841, 6198, 1, 1, 3640.79, 1359.95, 764.41, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200174, 68410, 870, 5841, 6198, 1, 1, 3607.40, 1272.33, 749.35, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200175, 68410, 870, 5841, 6198, 1, 1, 3640.79, 1297.37, 748.55, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200176, 68410, 870, 5841, 6198, 1, 1, 3615.75, 1485.12, 822.10, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200177, 68410, 870, 5841, 6198, 1, 1, 3599.06, 1234.78, 748.55, 0, 60, 0, 0),  -- 32378 Clearing a Path: Korune Sha-weaver
(9200178, 68401, 870, 5841, 6198, 1, 1, 3624.10, 1284.85, 748.55, 0, 60, 0, 0),  -- 32379 Legacy of the Korune: Korune Mutilator
(9200179, 68401, 870, 5841, 6198, 1, 1, 3640.79, 1522.67, 823.46, 0, 60, 0, 0),  -- 32379 Legacy of the Korune: Korune Mutilator
(9200180, 68401, 870, 5841, 6198, 1, 1, 3665.82, 1410.02, 772.83, 0, 60, 0, 0),  -- 32379 Legacy of the Korune: Korune Mutilator
(9200181, 68401, 870, 5841, 6198, 1, 1, 3590.71, 1485.12, 820.80, 0, 60, 0, 0),  -- 32379 Legacy of the Korune: Korune Mutilator
(9200182, 68401, 870, 5841, 6198, 1, 1, 3590.71, 1422.53, 799.74, 0, 60, 0, 0),  -- 32379 Legacy of the Korune: Korune Mutilator
(9200183, 68545, 870, 6134, 6148, 1, 1, -2797.92, 904.17, 1.13, 0, 60, 0, 0),  -- 32336 The Handle: Chief Ingoo Ingoo XVII
(9200184, 68378, 870, 5841, 6199, 1, 1, 3788.00, 1283.00, 758.74, 0, 120, 0, 0);  -- 32384 Trapping the Leader: Shan Kien (next to Fanlyr Silverthorn)
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9300115 AND 9300121;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(9300115, 216150, 870, 6134, 6612, 1, 1, -2166.67, 2366.67, 2.53, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300116, 216150, 870, 0, 0, 1, 1, -1835.42, 2361.98, 14.90, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300117, 216150, 870, 6134, 6612, 1, 1, -1916.67, 2319.79, 6.97, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300118, 216150, 870, 0, 0, 1, 1, -1794.79, 2352.60, 15.73, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300119, 216150, 870, 6134, 6612, 1, 1, -2007.29, 2385.42, 5.87, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300120, 216150, 870, 6134, 6612, 1, 1, -2116.67, 2540.10, 2.97, 0, 0, 0, 0, 1, 60, 255, 1),  -- 32144 Under Pressure: Horde Supply Crate
(9300121, 216150, 870, 6134, 6612, 1, 1, -2085.42, 2333.85, 6.64, 0, 0, 0, 0, 1, 60, 255, 1);  -- 32144 Under Pressure: Horde Supply Crate
-- Quest items from these (Wowhead "dropped by"; quest-only drops).
UPDATE `creature_template` SET `lootid` = `entry` WHERE `entry` IN (68401, 68410, 68545) AND `lootid` = 0;
DELETE FROM `creature_loot_template` WHERE (`entry`, `item`) IN ((68401, 92801), (68410, 92803), (68545, 92561));
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(68401, 92801, -100, 'REGULAR', 0, 1, 1),  -- Korune Mutilator: Korune Orders (32379)
(68410, 92803, -100, 'REGULAR', 0, 1, 1),  -- Korune Sha-weaver: Sealed Korune Artifact (32379)
(68545, 92561, -100, 'REGULAR', 0, 1, 1);  -- Chief Ingoo Ingoo XVII: Mallet Handle (32336 The Handle)
