-- q6-classic-quests, pass 8 (2026-12-11, overnight). Idempotent.

-- 27969 Make Yourself Useful (Uldum, Schnottz's Landing): "persuade 6 Slacking Laborers". The laborers (47292, 26 spawns)
--    have the gossip line "Enough slacking! You're behind schedule..." but nothing behind it. Picking it gives one
--    "Slackers Motivated" (47127), closes the window and the laborer leaves (respawns on its timer), so each counts once.
--    The line shows only while the quest is in the log.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12238 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 12238, 0, 0, 0, 9, 0, 27969, 0, 0, 0, 0, 0, '', 'Slacking Laborer gossip: only with 27969 Make Yourself Useful taken');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 47292 AND `source_type` = 0 AND `id` IN (1, 2, 3);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(47292, 0, 1, 2, 62, 0, 100, 0, 12238, 0, 0, 0, 0, 33, 47127, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Slacking Laborer - On Gossip Select - Quest Credit Slackers Motivated (27969)'),
(47292, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Slacking Laborer - Linked - Close Gossip'),
(47292, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Slacking Laborer - Linked - Despawn (back to work)');

-- "Go to / explore X" objectives whose credit came from a script: entering the area counts.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (27511, 29109);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5431, 27511, 45757, '27511 The Thrill of Discovery (Uldum): Chamber of the Stars = Ancient Mechanism examined'),
(384, 29109, 52303, '29109 Mor''shan Caravan Pick-Up (N. Barrens): Dreadmist Peak reached (caravan ride is not scripted)');

-- "Speak to X" whose credit came from a scripted event (spirit vision, walk out back): talking to the NPC counts.
-- 25334 The Looming Threat (Mount Hyjal): Farseer Gadra -> "Share in Farseer Gadra's Spirit Vision" (40307).
-- 28267 Firing Squad (Uldum): Commander Schnottz 47972 -> "Went 'Out Back' With Schnottz" (48189).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (39226, 47972, 45172) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (39226, 47972, 45172) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(39226, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 40307, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Farseer Gadra - On Gossip Hello - Quest Credit Spirit Vision (25334)'),
(47972, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 48189, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Commander Schnottz - On Gossip Hello - Quest Credit Out Back (28267)'),
-- 27516 Wings Over Highbank (Twilight Highlands): Thordun's "I'm ready. Let's go!" had nothing behind it; picking it
--    gives "Thordun Hammerblow Flown to Highbank" (45767); fly to Highbank yourself to hand in.
(45172, 0, 0, 1, 62, 0, 100, 0, 12055, 0, 0, 0, 0, 33, 45767, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Thordun Hammerblow - On Gossip Select - Quest Credit Flown to Highbank (27516)'),
(45172, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Thordun Hammerblow - Linked - Close Gossip');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12055 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 12055, 0, 0, 0, 9, 0, 27516, 0, 0, 0, 0, 0, '', 'Thordun Hammerblow gossip: only with 27516 Wings Over Highbank taken');

-- Escort / ride / signal objectives whose credit came from an unscripted event: reaching the place counts.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (13975, 26219, 26221, 25587);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(380, 13975, 65892, '13975 Crossroads Caravan Delivery (N. Barrens): reaching The Crossroads = caravan escorted'),
(4976, 26219, 42487, '26219 Full Circle (Vashj''ir): Darkbreak Cove reached = cove secured'),
(4976, 26221, 42487, '26221 Full Circle (Vashj''ir): Darkbreak Cove reached = cove secured'),
(5057, 25587, 46312, '25587 Gimme Shelter! (Kelp''thar): Smuggler''s Scar = Adarrah signaled (she waits there to take the quest)');

-- 25514 Breaking the Bonds (Mount Hyjal): the first Rod of Subjugation gives its credit on use; the second only set data.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 202955 AND `source_type` = 1 AND `id` = 1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(202955, 1, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 40545, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rod of Subjugation - On Use - Quest Credit Second Rod Disabled (25514)');

-- Talking to the NPC counts (the scripted scene behind it is missing):
-- 28378 Find Fanny (Twilight Highlands): the lost Fanny Thundermar (48499) -> "Fanny Thundermar Rescued" (48489).
-- 28413 Words and Music By... (Twilight Highlands): Russell Brower (48366, also giver / hand-in) -> "Create a Song" (48712).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (48499, 48366) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (48499, 48366) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(48499, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 48489, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Fanny Thundermar - On Gossip Hello - Quest Credit Fanny Rescued (28378)'),
(48366, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 48712, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Russell Brower - On Gossip Hello - Quest Credit Create a Song (28413)');

-- Twilight Highlands caravan escorts (Hammelhand's Caravan Escort Tracker 48762; the caravan is not scripted):
--    28409 Something Brewed: bring it back to Kirthaven (5143); 28864 Beer Run: to Thundermar (5142).
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (28409, 28864);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5143, 28409, 48762, '28409 Something Brewed: back in Kirthaven = supply caravan escorted'),
(5142, 28864, 48762, '28864 Beer Run: back in Thundermar = supply caravan escorted');

-- 27778 Hacking the Wibson (Uldum): the Wibson Mainframe (46715) has no gossip / spellclick; walking up to it on top of
--    the M.A.C. Diver hacks it.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 27778;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(46715, 6, 27778, 47028, 0, 1, '27778 Hacking the Wibson: next to the Wibson Mainframe = hacked');
