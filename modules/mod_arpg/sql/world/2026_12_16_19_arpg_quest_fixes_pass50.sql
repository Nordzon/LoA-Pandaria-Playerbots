-- ARPG quest fixes, pass 50 (2026-12-16, owner report). Idempotent.

-- 25701 / 26171 You Are Rakh'likh, Demon (Blasted Lands, Cataclysm versions of 3628): the Deathly Usher (8816) has nothing to
--    say. Its C++ script npc_deathly_usher offers the teleport only for the old 3628 with item 10757. Replaced by SmartAI on the
--    same gossip menu (1541 option 0 "I wish to face the Defiler."): shown while 3628, 25701 or 26171 is taken, it casts
--    12885 (Teleport to the Rise of the Defiler, -11238 -2832 158) on the player.
UPDATE `creature_template` SET `ScriptName` = '', `AIName` = 'SmartAI' WHERE `entry` = 8816;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 8816 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(8816, 0, 0, 1, 62, 0, 100, 0, 1541, 0, 0, 0, 11, 12885, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Deathly Usher - On Gossip Option 0 Selected - Cast Teleport to the Rise of the Defiler on invoker (ARPG pass 50)'),
(8816, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Deathly Usher - Linked - Close Gossip (ARPG pass 50)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 1541 AND `SourceEntry` = 0 AND `ElseGroup` IN (1, 2);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
  `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`,
  `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 1541, 0, 0, 1, 9, 0, 25701, 0, 0, 0, 0, 0, '', 'Deathly Usher: teleport option while 25701 You Are Rakh''likh, Demon is taken (ARPG)'),
(15, 1541, 0, 0, 2, 9, 0, 26171, 0, 0, 0, 0, 0, '', 'Deathly Usher: teleport option while 26171 You Are Rakh''likh, Demon is taken (ARPG)');

-- Same quests, "Razelikh's soul imprisoned" (credit 41292 Loramus the Defiled, spawned next to Razelikh on the Rise): the
--    Stone Knife of Sealing (56012, spell 77380: dummy on the target) has no script. Used on / next to Loramus the Defiled
--    (10 yd) it gives the credit (near credit; both tables bound to the script again).
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 77380;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `event_quest`, `comment`) VALUES
(77380, 41292, 10, 41292, 0, 0, '25701 / 26171 You Are Rakh''likh, Demon: Stone Knife of Sealing used on Loramus the Defiled = soul imprisoned');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
