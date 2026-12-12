-- Quest pass 24 (2026-12-12): hand-in NPCs TDB 12.1 names but nobody spawned (Wowhead pins; links from TDB).
DELETE FROM `creature` WHERE `guid` BETWEEN 9200186 AND 9200188;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200186, 67386, 870, 6134, 6371, 1, 1, -2583.42, 2179.17, 0.00, 3.14, 120, 0, 0),   -- Sky Admiral Rogers, by the Sky Marshal (z as his)
(9200187, 67536, 870, 6134, 6371, 1, 1, -1922.92, 1729.17, 0.60, 0, 120, 0, 0),     -- Sezik Steampot (Domination Point)
(9200188, 68025, 1, 6453, 4866, 1, 1, -1261.36, -5553.74, 20.97, 0, 120, 0, 0);     -- Thrall (Northern Barrens, rebels' camp)
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(67386, 32451), (67386, 32452),   -- Send A Message, And Then There Were Goblins (Alliance)
(67536, 32197), (67536, 32199),   -- Mystery Meatloaf, Krasarang Steampot (Horde)
(68025, 32319);                   -- Find Thrall! (Horde)
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (67386, 67536, 68025);

-- APPROX 32156 It's Only Right (Horde, Krasarang): "retrieve 7 dog tags from the Fallen Shieldwall Soldiers" - the bodies had
-- no click / loot. Here: talk to a fallen soldier with the quest taken = his dog tag (SmartAI add item), the body goes.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 68700;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 68700 AND `id` IN (50, 51);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`,
  `target_y`, `target_z`, `target_o`, `comment`) VALUES
(68700, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 56, 93009, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32156 It''s Only Right: hello = dog tag taken'),
(68700, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 41, 1000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32156 It''s Only Right: the body goes');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 68700 AND `SourceGroup` IN (51, 52);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 51, 68700, 0, 0, 9, 0, 32156, 0, 0, 0, 0, 0, '', 'ARPG 32156: only with the quest taken'),
(22, 52, 68700, 0, 0, 9, 0, 32156, 0, 0, 0, 0, 0, '', 'ARPG 32156: only with the quest taken');
