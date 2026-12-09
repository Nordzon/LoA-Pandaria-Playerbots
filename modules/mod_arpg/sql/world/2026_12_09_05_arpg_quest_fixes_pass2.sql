-- q4-pandaria-quests pass 2 (fix-quests skill, 2026-12-09). Idempotent.

-- 1. "Explore" credits: entering the area gives the credit (World/QuestCredit.cpp, ArpgQuestAreaScript).
CREATE TABLE IF NOT EXISTS `arpg_quest_area_credit` (
  `area_id` INT UNSIGNED NOT NULL, `quest_id` INT UNSIGNED NOT NULL, `credit_entry` INT UNSIGNED NOT NULL,
  `comment` VARCHAR(128) NOT NULL DEFAULT '', PRIMARY KEY (`area_id`, `credit_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (33161);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(6773, 33161, 73574, '33161 A Timeless Tour: Old Pi''jiu'),
(6841, 33161, 73575, '33161 A Timeless Tour: Red Stone Run'),
(6824, 33161, 73576, '33161 A Timeless Tour: Croaking Hollow'),
(6780, 33161, 73577, '33161 A Timeless Tour: Cavern of Lost Spirits'),
(6835, 33161, 73578, '33161 A Timeless Tour: The Misty Strand'),
(6825, 33161, 73579, '33161 A Timeless Tour: Firewalker Ruins');

-- 2. "Fly through" credits: coming within `range` of a spawn gives the credit once per spawn (ArpgQuestAreaScript too).
--    30152 The Sky Race / 30187 Flight Training (Jade Forest, Instructor Windblade): the 10 Race Flags (58437, 58479-58487) count
--    as Checkpoint 58438 within 30 yd (several flags sit on the sea surface, z 0; retail balloons float higher); the Finish Line
--    (58530, spawned below) counts only after the 10 checkpoints.
DROP TABLE IF EXISTS `arpg_quest_pass_credit`;   -- all rows are (re)inserted below and by later pass files
CREATE TABLE `arpg_quest_pass_credit` (
  `creature_entry` INT UNSIGNED NOT NULL, `range` FLOAT NOT NULL DEFAULT 15, `quest_id` INT UNSIGNED NOT NULL,
  `credit_entry` INT UNSIGNED NOT NULL, `need_objective` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'quest_objective.id done first',
  `amount` TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'credits per spawn',
  `comment` VARCHAR(128) NOT NULL DEFAULT '', PRIMARY KEY (`creature_entry`, `quest_id`, `credit_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (30152, 30187, 30051);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`)
SELECT f.entry, 30, q.quest, 58438, 0, CONCAT(q.quest, ' ', q.title, ': Race Flag ', f.entry, ' = Checkpoint')
FROM (SELECT 58437 AS entry UNION ALL SELECT 58479 UNION ALL SELECT 58480 UNION ALL SELECT 58481 UNION ALL SELECT 58482
      UNION ALL SELECT 58483 UNION ALL SELECT 58484 UNION ALL SELECT 58485 UNION ALL SELECT 58486 UNION ALL SELECT 58487) f
CROSS JOIN (SELECT 30152 AS quest, 'The Sky Race' AS title UNION ALL SELECT 30187, 'Flight Training: In Due Course') q;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(58530, 20, 30152, 58530, 263919, '30152 The Sky Race: under the Finish Line after the 10 checkpoints');

-- 30051 The Great Water Hunt (Valley of the Four Winds, Gilded Fan): "help Mudmug collect 30 pawfuls of Gladewater" from the
--    Swirling Pools (58786, 13 spawns). Mudmug's escort is not scripted: walking up to a pool gives 3 pawfuls (13 x 3 = 39 >= 30).
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(58786, 6, 30051, 58793, 0, 3, '30051 The Great Water Hunt: Swirling Pool = 3 Gladewater');

-- test spot next to Race Flag 58484 (85-quest-credit pass test)
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('sky-race-flag', 870, 1281.0, -3015.0, 60.5, 0, 'q4 pass 2: next to Race Flag 58484 (Sky Race checkpoint)');

-- 3. 30929 Bad Yak (Townlong Steppes): pet / feed an apple / nudge / try to mount Ruthers (61163). Retail used a gossip menu that
--    our DB lacks; menu 910263 has the four actions (only with the quest open), each gives its credit 61606-61609.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910263 WHERE `entry` = 61163;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 61163 AND `ScriptName` = '';
DELETE FROM `npc_text` WHERE `ID` = 910263;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910263, 'The big yak eyes you sideways and snorts. He does not look like he wants company.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910263;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910263, 910263, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910263;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`,
    `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910263, 0, 0, 'Gently pet Ruthers.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(910263, 1, 0, 'Offer Ruthers an apple.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(910263, 2, 0, 'Lightly nudge Ruthers.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(910263, 3, 0, 'Attempt to mount Ruthers.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910263;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 910263, 0, 0, 0, 9, 0, 30929, 0, 0, 0, 0, 0, '', 'ARPG q4: Ruthers options only with 30929 Bad Yak in the log'),
(15, 910263, 1, 0, 0, 9, 0, 30929, 0, 0, 0, 0, 0, '', 'ARPG q4: Ruthers options only with 30929 Bad Yak in the log'),
(15, 910263, 2, 0, 0, 9, 0, 30929, 0, 0, 0, 0, 0, '', 'ARPG q4: Ruthers options only with 30929 Bad Yak in the log'),
(15, 910263, 3, 0, 0, 9, 0, 30929, 0, 0, 0, 0, 0, '', 'ARPG q4: Ruthers options only with 30929 Bad Yak in the log');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 61163 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(61163, 0, 0, 1, 62, 0, 100, 0, 910263, 0, 0, 0, 0, 33, 61606, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - On Gossip Option 0 - Credit Gently pet Ruthers (30929)'),
(61163, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - Linked - Close Gossip'),
(61163, 0, 2, 3, 62, 0, 100, 0, 910263, 1, 0, 0, 0, 33, 61607, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - On Gossip Option 1 - Credit Offer Ruthers an apple (30929)'),
(61163, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - Linked - Close Gossip'),
(61163, 0, 4, 5, 62, 0, 100, 0, 910263, 2, 0, 0, 0, 33, 61608, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - On Gossip Option 2 - Credit Lightly nudge Ruthers (30929)'),
(61163, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - Linked - Close Gossip'),
(61163, 0, 6, 7, 62, 0, 100, 0, 910263, 3, 0, 0, 0, 33, 61609, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - On Gossip Option 3 - Credit Attempt to mount Ruthers (30929)'),
(61163, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ruthers - Linked - Close Gossip');

-- 4. 31319 Emergency Response (Jade Forest): "use Cho's Fireworks near Admiral Taylor, Mishka and Sully". The fireworks (item 86511,
--    spell 125923) only had a script effect. Casting it now credits each of the three standing within 20 yd (World/QuestCredit.cpp).
--    Admiral Taylor (64491) had no spawn: placed at his Wowhead pin, z from the object 4.7 yd away.
CREATE TABLE IF NOT EXISTS `arpg_quest_spell_near_credit` (
  `spell_id` INT UNSIGNED NOT NULL, `creature_entry` INT UNSIGNED NOT NULL, `range` FLOAT NOT NULL DEFAULT 20,
  `credit_entry` INT UNSIGNED NOT NULL, `comment` VARCHAR(128) NOT NULL DEFAULT '', PRIMARY KEY (`spell_id`, `creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` IN (125923);
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(125923, 64491, 20, 64491, '31319 Emergency Response: Cho''s Fireworks near Admiral Taylor'),
(125923, 64493, 20, 64493, '31319 Emergency Response: Cho''s Fireworks near Mishka'),
(125923, 64494, 20, 64494, '31319 Emergency Response: Cho''s Fireworks near Sully');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
DELETE FROM `creature` WHERE `guid` BETWEEN 9200100 AND 9200199;   -- hand spawns of the quest passes
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `MovementType`) VALUES
(9200100, 64491, 870, 5785, 0, 1, 1, 766.50, -1871.98, 62.43, 0, 300, 0);   -- 31319 Admiral Taylor (Wowhead pin; z = terrain, .arpg test height)

-- 5. Missing spawns from Wowhead pins, z from `.arpg test height` (terrain under the pin):
--    Race Flag 58480 (the 10th checkpoint, the only flag without a spawn) and the Sky Race Finish Line 58530 at The Arboretum;
--    Ben of the Booming Voice 70398 (32684 You Want Fish?, 32685 No Fishing Pole Necessary!; giver + ender).
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `MovementType`) VALUES
(9200101, 58480, 870, 5785, 6012, 1, 1, 2479.23, -2835.68, 3.75, 0, 300, 0),
(9200102, 58530, 870, 5785, 5931, 1, 1, 1473.93, -2640.15, 230.29, 0, 300, 0),
(9200103, 70398, 870, 5805, 5983, 1, 1, -625.93, 559.67, 147.78, 0, 300, 0);
