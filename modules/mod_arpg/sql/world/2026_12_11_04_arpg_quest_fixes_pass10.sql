-- q6-classic-quests, pass 10 (2026-12-11, overnight). Idempotent.

-- Quests with no hand-in NPC in our DB, TrinityCore TDB, TCPP (Cataclysm) or on Wowhead: Blizzard turned them in from
-- the quest log. QUEST_FLAGS_AUTO_SUBMIT (0x100000) gives the "click to complete" popup once the objectives are done
-- (the server accepts it in HandleQuestgiverCompleteQuest). 28745's TDB ender Jez Goodgrind 49336 has no spawn anywhere.
UPDATE `quest_template` SET `Flags` = `Flags` | 0x100000 WHERE `ID` IN (
  28252, 28435,  -- The Kodocaller's Horn (Burning Steppes)
  26553,         -- High Priestess Jeklik (Cape of Stranglethorn)
  29437,         -- The Fallen Guardian (Mount Hyjal)
  27940,         -- Dirty Birds (Uldum)
  28745);        -- Screechy Keen (Winterspring)

-- 27468 Siege Tank Rescue (Twilight Highlands): the Siege Tank Commander's line "Here are some spare parts. I'll cover
--    you while you make repairs!" had nothing behind it. Picking it = "Commander Spoken To"; the defence is not scripted,
--    so standing by the Highbank Siege Tank (45526) afterwards = "Siege Tank Defended".
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 45524 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 45524 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(45524, 0, 0, 1, 62, 0, 100, 0, 12042, 0, 0, 0, 0, 33, 45580, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Siege Tank Commander - On Gossip Select - Quest Credit Commander Spoken To (27468)'),
(45524, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Siege Tank Commander - Linked - Close Gossip');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12042 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 12042, 0, 0, 0, 9, 0, 27468, 0, 0, 0, 0, 0, '', 'Siege Tank Commander gossip: only with 27468 Siege Tank Rescue taken');
-- 27622 Mo' Better Shredder (Twilight Highlands): clicking a Salvageable Shredder (46100) locates it; the Salvage Expert
--    and the attack are not scripted, so staying by the shredder afterwards = "Defended".
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (27468, 27622);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(45526, 15, 27468, 45581, 266848, 1, '27468 Siege Tank Rescue: by the Highbank Siege Tank after talking to the commander = defended'),
(46100, 10, 27622, 46109, 264806, 1, '27622 Mo'' Better Shredder: by the located Salvageable Shredder = defended');

-- Ride / hold / defend objectives whose event is not scripted: reaching the hand-in's area counts.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (25951, 26388, 29111);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(4968, 25951, 42135, '25951 Final Judgement (Vashj''ir): Quel''Dormir Terrace reached = eastern end held'),
(5136, 26388, 42977, '26388 Twilight Skies: Dragonmaw Port (Twilight Highlands) reached = flew with the Horde fleet'),
(1703, 29111, 52326, '29111 Mor''shan Caravan Delivery: The Mor''shan Rampart reached = caravan ride defended');
-- 29111: "Speak to Nagala Whipshank" (52505) = talk to Nagala (52207).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 52207 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 52207 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(52207, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 52505, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Nagala Whipshank - On Gossip Hello - Quest Credit Speak to Nagala (29111)');
