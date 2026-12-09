-- q4-pandaria-quests pass 5 (fix-quests skill, 2026-12-09): more scripted quests with a simple route. Idempotent.

-- 1. Arriving somewhere = the objective (arpg_quest_area_credit, only while the quest is open).
--    29930 What's Mined Is Yours (Jade Forest): retail rode a Jade Cart with Hao Mann from Greenstone Quarry back to Emperor's Omen;
--    reaching Emperor's Omen (5962, where Foreman Mann takes the quest in) = "Jade Delivered" (56508).
--    29744 Some "Pupil of Nature" (Jade Forest): "investigate the Woods of the Lost" - entering the Woods (5966) = credit 56704.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (29930, 29744);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5962, 29930, 56508, '29930 What''s Mined Is Yours: back at Emperor''s Omen'),
(5966, 29744, 56704, '29744 Some "Pupil of Nature": in the Woods of the Lost');

-- 2. 31277 Surprise Attack! (Townlong Steppes): "meet up with Ban Bearheart outside Niuzao Temple" - coming within 25 yd of Ban
--    Bearheart (63908, outside the temple) = "Join Battle" (63911). The hand-in stays with Ban at the Shado-Pan Garrison.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 31277;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(63908, 25, 31277, 63911, 0, '31277 Surprise Attack!: met Ban Bearheart outside Niuzao Temple');

-- 3. 30282 Burning Away the Filth (Kun-Lai): each use of the Shado-Pan Torch (84781, spell 123301) burns one Shao-Tien Banner (63076).
--    The banner target of the retail spell is not in our data.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (123301);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(123301, 63076, 0, '30282 Burning Away the Filth: Shado-Pan Torch used = banner burned');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 4. 30052 Weed War (Valley of the Four Winds, Gai Lan's field west of Farmer Gai Lan): pull 100 weeds. No weed was spawned.
--    14 Ugly / Nasty Weeds (57306 / 57308) on the 7 Wowhead pin spots (z from `.arpg test height`, flat field 165.94).
--    Clicking one (only with the quest open) casts the retail pull spell 108197, whose KILL_CREDIT effects give "Weeds pulled"
--    (57358) to the clicker; the weed then disappears and grows back after 15 s.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216, `AIName` = 'SmartAI' WHERE `entry` IN (57306, 57308) AND `ScriptName` = '';
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (57306, 57308);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(57306, 108197, 1, 0),   -- cast_flags 1: the clicker casts (the credit effects hit the caster)
(57308, 108197, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (57306, 57308);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 57306, 108197, 0, 0, 9, 0, 30052, 0, 0, 0, 0, 0, '', 'ARPG q4: Ugly Weed click only with 30052 Weed War active'),
(18, 57308, 108197, 0, 0, 9, 0, 30052, 0, 0, 0, 0, 0, '', 'ARPG q4: Nasty Weed click only with 30052 Weed War active');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (57306, 57308) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(57306, 0, 0, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 41, 500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ugly Weed - On Spellclick - Despawn (30052 Weed War, respawn 15 s)'),
(57308, 0, 0, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 41, 500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nasty Weed - On Spellclick - Despawn (30052 Weed War, respawn 15 s)');
DELETE FROM `creature` WHERE `guid` BETWEEN 9200118 AND 9200131;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `MovementType`, `wander_distance`) VALUES
(9200118, 57306, 870, 5805, 5992, 1, 1, -254.37, 1179.82, 165.94, 0, 15, 0, 0),
(9200119, 57308, 870, 5805, 5992, 1, 1, -251.37, 1176.82, 165.94, 0, 15, 0, 0),
(9200120, 57306, 870, 5805, 5992, 1, 1, -222.97, 1171.97, 165.94, 0, 15, 0, 0),
(9200121, 57308, 870, 5805, 5992, 1, 1, -219.97, 1168.97, 165.94, 0, 15, 0, 0),
(9200122, 57306, 870, 5805, 5992, 1, 1, -249.13, 1171.97, 165.94, 0, 15, 0, 0),
(9200123, 57308, 870, 5805, 5992, 1, 1, -246.13, 1168.97, 165.94, 0, 15, 0, 0),
(9200124, 57306, 870, 5805, 5992, 1, 1, -217.73, 1156.27, 165.94, 0, 15, 0, 0),
(9200125, 57308, 870, 5805, 5992, 1, 1, -214.73, 1153.27, 165.94, 0, 15, 0, 0),
(9200126, 57306, 870, 5805, 5992, 1, 1, -233.43, 1156.27, 165.94, 0, 15, 0, 0),
(9200127, 57308, 870, 5805, 5992, 1, 1, -230.43, 1153.27, 165.94, 0, 15, 0, 0),
(9200128, 57306, 870, 5805, 5992, 1, 1, -264.83, 1148.42, 165.94, 0, 15, 0, 0),
(9200129, 57308, 870, 5805, 5992, 1, 1, -261.83, 1145.42, 165.94, 0, 15, 0, 0),
(9200130, 57306, 870, 5805, 5992, 1, 1, -270.07, 1156.27, 165.94, 0, 15, 0, 0),
(9200131, 57308, 870, 5805, 5992, 1, 1, -267.07, 1153.27, 165.94, 0, 15, 0, 0);
