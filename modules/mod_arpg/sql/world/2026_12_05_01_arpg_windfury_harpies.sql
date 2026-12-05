-- Quest 743 "Dangers of the Windfury" (owner 2026-12-05): the quest map marks two talon areas in Mulgore but the northern
-- one (between Bloodhoof and Thunder Bluff) had no harpies. 10 spawns there (6 Windfury Harpies 2962, 4 Wind Witches 2963),
-- copied from an existing spawn of each (261585 harpy, 261586 witch); ground heights from the navmesh
-- (contrib/headless-client/navpath). Idempotent.
DELETE FROM `creature` WHERE `guid` BETWEEN 9200001 AND 9200010;
DROP TEMPORARY TABLE IF EXISTS `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200001, `position_x` = -1760, `position_y` = 300, `position_z` = 72.322, `orientation` = 0.0;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200002, `position_x` = -1730, `position_y` = 300, `position_z` = 64.416, `orientation` = 0.6;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261586;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200003, `position_x` = -1700, `position_y` = 300, `position_z` = 53.596, `orientation` = 1.2;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200004, `position_x` = -1670, `position_y` = 330, `position_z` = 77.101, `orientation` = 1.8;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200005, `position_x` = -1700, `position_y` = 360, `position_z` = 74.874, `orientation` = 2.4;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261586;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200006, `position_x` = -1740, `position_y` = 360, `position_z` = 89.276, `orientation` = 3.0;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200007, `position_x` = -1675, `position_y` = 400, `position_z` = 99.967, `orientation` = 3.6;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261586;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200008, `position_x` = -1710, `position_y` = 420, `position_z` = 93.842, `orientation` = 4.2;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261585;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200009, `position_x` = -1745, `position_y` = 410, `position_z` = 99.836, `orientation` = 4.8;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
CREATE TEMPORARY TABLE `arpg_tmp_spawn` SELECT * FROM `creature` WHERE `guid` = 261586;
UPDATE `arpg_tmp_spawn` SET `guid` = 9200010, `position_x` = -1725, `position_y` = 385, `position_z` = 85.697, `orientation` = 5.4;
INSERT INTO `creature` SELECT * FROM `arpg_tmp_spawn`;
DROP TEMPORARY TABLE `arpg_tmp_spawn`;
