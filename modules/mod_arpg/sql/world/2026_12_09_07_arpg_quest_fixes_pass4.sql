-- q4-pandaria-quests pass 4 (fix-quests skill, 2026-12-09): simplified versions of scripted quests. Idempotent.

-- 1. Item spells that only summoned / auraed: the cast now gives the credit.
--    30795 Staying Connected: the Tongue of Ba-Shon (81712, spell 118927 "Spirit Talking") in the Valley of Emperors (Chos spirit
--    61297 is summoned as before; the credit 61166 came from that scene).
--    30930 Pick a Yak: the Yak Lasso (82468, spell 120084) on a Wild Townlong Yak within 15 yd = "Suitable Yak Found" (61664); retail
--    added a temperament fight first.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (118927);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(118927, 61166, 0, '30795 Staying Connected: Tongue of Ba-Shon used (Valley of Emperors)');
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` IN (120084);
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(120084, 61635, 15, 61664, '30930 Pick a Yak: Yak Lasso on a Wild Townlong Yak');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 2. Kills that were meant to feed a scene: the kill gives the credit (only counts with the quest open).
--    31186 Dog Food (Dread Wastes): Dog eats the remains of 10 Rockshell Snapclaws -> killing a Snapclaw (63369) = "Dog Fed" 63995.
--    Only 1 Snapclaw was spawned: 14 more from Wowhead pins under water, z = seabed (`.arpg test height`).
--    29967 Boom Goes the Doonamite! (Jade Forest): the Jinyu wave is a scripted event; the Riverstride Jinyu (56289, 12 spawns east
--    of Rivett) count as the attackers (56620).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 63369 AND `source_type` = 0 AND `id` = 3;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 56289 AND `source_type` = 0 AND `id` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(63369, 0, 3, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 33, 63995, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rockshell Snapclaw - On Death - Quest Credit Dog Fed (31186 Dog Food)'),
(56289, 0, 1, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 33, 56620, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Riverstride Jinyu - On Death - Quest Credit Jinyu Attackers Slain (29967 Boom Goes the Doonamite!)');
DELETE FROM `creature` WHERE `guid` BETWEEN 9200104 AND 9200117;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `MovementType`, `wander_distance`) VALUES
(9200104, 63369, 870, 6138, 0, 1, 1, -1416.92, 4052.27, -46.08, 0, 120, 1, 5),
(9200105, 63369, 870, 6138, 0, 1, 1, -1381.23, 4030.86, -44.12, 0, 120, 1, 5),
(9200106, 63369, 870, 6138, 0, 1, 1, -1359.82, 3955.93, -42.77, 0, 120, 1, 5),
(9200107, 63369, 870, 6138, 0, 1, 1, -1295.58, 3913.12, -46.19, 0, 120, 1, 5),
(9200108, 63369, 870, 6138, 0, 1, 1, -1366.96, 3902.41, -44.31, 0, 120, 1, 5),
(9200109, 63369, 870, 6138, 0, 1, 1, -1259.90, 3881.00, -45.36, 0, 120, 1, 5),
(9200110, 63369, 870, 6138, 0, 1, 1, -1409.78, 3870.30, -44.76, 0, 120, 1, 5),
(9200111, 63369, 870, 6138, 0, 1, 1, -1331.27, 3848.89, -43.55, 0, 120, 1, 5),
(9200112, 63369, 870, 6138, 0, 1, 1, -1302.72, 3827.48, -44.52, 0, 120, 1, 5),
(9200113, 63369, 870, 6138, 0, 1, 1, -1309.86, 3763.26, -45.10, 0, 120, 1, 5),
(9200114, 63369, 870, 6138, 0, 1, 1, -1366.96, 3763.26, -44.13, 0, 120, 1, 5),
(9200115, 63369, 870, 6138, 0, 1, 1, -1381.23, 3720.44, -45.59, 0, 120, 1, 5),
(9200116, 63369, 870, 6138, 0, 1, 1, -1424.06, 3795.37, -48.80, 0, 120, 1, 5),
(9200117, 63369, 870, 6138, 0, 1, 1, -1388.37, 3784.67, -46.51, 0, 120, 1, 5);

-- 3. 29725 SI:7 Report: Fire From the Sky (Jade Forest): retail plays a flashback where you scout three shrines as Sully. Like
--    29733 (pass 1): talking to Sully "The Pickle" McLeary (55282, giver + ender) gives the four credits while the quest is open.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 55282 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 55282 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(55282, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 55349, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sully - On Gossip Hello - Quest Credit southeastern shrine (29725)'),
(55282, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 55350, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sully - On Gossip Hello - Quest Credit southwestern shrine (29725)'),
(55282, 0, 2, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 55351, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sully - On Gossip Hello - Quest Credit northern shrine (29725)'),
(55282, 0, 3, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 55352, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sully - On Gossip Hello - Quest Credit return to camp (29725)');

-- 4. 31022 Kypari Zar (Dread Wastes): using the Sonar Tower (212933, goober) = "Sonar Tower examined" (63286); retail then ran a
--    defense event for Korven the Prime that our DB lacks, so the same use also gives "Korven the Prime defended" (63287).
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 212933 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 212933 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(212933, 1, 0, 0, 70, 0, 100, 0, 2, 0, 0, 0, 0, 33, 63286, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sonar Tower - On GO State Change - Quest Credit Sonar Tower examined (31022)'),
(212933, 1, 1, 0, 70, 0, 100, 0, 2, 0, 0, 0, 0, 33, 63287, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Sonar Tower - On GO State Change - Quest Credit Korven defended (31022, event not scripted)');

-- 5. 30240 Survival Ring: Flame / 30242 Survival Ring: Blades (Kun-Lai, Yumi Goldenpaw): retail made you survive 60 s of flames /
--    blades in the ring east of Yumi. The hazards are not scripted: stepping into the ring (Survival Ring Flames Controller 58953,
--    ring centre ~18 yd west of it) gives the credit while the quest is open.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (30240, 30242);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(58953, 22, 30240, 58967, 0, '30240 Survival Ring: Flame: enter the ring'),
(58953, 22, 30242, 64895, 0, '30242 Survival Ring: Blades: enter the ring');

-- 6. Tai Ho searches the bodies (Townlong Steppes). His follower script is missing; instead each kill rolls every piece at 35 %
--    (an already found piece is ignored), so about 6-8 kills finish the quest. Credits only count with the quest open.
--    30921 The Motives of the Mantid: mantid of Kri'vess (61376, 61377, 62572, 62602) -> clues 61400-61403.
--    30925 Niuzao's Price: mantid of the Sra'thik Incursion (61516, 61517, 61518) -> statuette head/body/legs/tail 61676/61674/61673/61675.
UPDATE `creature_template` SET `AIName` = 'SmartAI'
WHERE `entry` IN (61376, 61377, 62572, 62602, 61516, 61517, 61518) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `id` BETWEEN 50 AND 53
  AND `entryorguid` IN (61376, 61377, 62572, 62602, 61516, 61517, 61518);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
SELECT m.entry, 0, 50 + p.n, 0, 6, 0, 35, 0, 0, 0, 0, 0, 0, 33, p.credit, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
       CONCAT('Mantid - On Death (35%) - Quest Credit ', p.what, ' (Tai Ho search)')
FROM (SELECT 61376 AS entry, 1 AS grp UNION ALL SELECT 61377, 1 UNION ALL SELECT 62572, 1 UNION ALL SELECT 62602, 1
      UNION ALL SELECT 61516, 2 UNION ALL SELECT 61517, 2 UNION ALL SELECT 61518, 2) m
JOIN (SELECT 1 AS grp, 0 AS n, 61400 AS credit, '30921 First Clue' AS what UNION ALL SELECT 1, 1, 61401, '30921 Second Clue'
      UNION ALL SELECT 1, 2, 61402, '30921 Third Clue' UNION ALL SELECT 1, 3, 61403, '30921 Fourth Clue'
      UNION ALL SELECT 2, 0, 61676, '30925 Statuette Head' UNION ALL SELECT 2, 1, 61674, '30925 Statuette Body'
      UNION ALL SELECT 2, 2, 61673, '30925 Statuette Legs' UNION ALL SELECT 2, 3, 61675, '30925 Statuette Tail') p ON p.grp = m.grp;
