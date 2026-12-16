-- Quest pass 33 (2026-12-16, unattended): "use the item at the object" quests whose item spell does nothing here, and a
-- daily whose object casts a spell missing from our client data. Idempotent.
--
-- arpg_quest_spell_near_credit learns gameobjects: is_object = 1 means creature_entry holds a gameobject entry
-- (code: World/QuestCredit.cpp ApplyQuestCredit). Rows:
--   8149 Honoring a Hero (Alliance, Harvest Festival): Uther's Tribute (item 19850, spell 24194 = script effect, no script)
--        used within 25 yd of Uther's Tomb Statue (gameobject 1323, Western Plaguelands) -> Tomb Credit 108639.
--   8150 Honoring a Hero (Horde): Grom's Tribute (19851, spell 24195) at Grom's Monument (1324, Ashenvale) -> 108644.
--   29377 A Time to Break Down (Hallow's End): Dousing Agent (68647, spell 96022 = dummy) within 25 yd of the Stormwind
--        Wickerman (209139) -> 53737 (retail casts 99930 from a script; nothing casts it here).
--   29371 A Time to Lose: Dousing Agent (68648, spell 95964) at the Wickerman in the Ruins of Lordaeron (209140) -> 53737.
SET @arpg_c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'arpg_quest_spell_near_credit' AND COLUMN_NAME = 'is_object');
SET @arpg_s := IF(@arpg_c = 0, 'ALTER TABLE `arpg_quest_spell_near_credit` ADD COLUMN `is_object` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1 = creature_entry is a gameobject entry (pass 33)'' AFTER `credit_entry`', 'SELECT 1');
PREPARE arpg_st FROM @arpg_s;
EXECUTE arpg_st;
DEALLOCATE PREPARE arpg_st;
-- event_quest: also mark that quest's event as happened in range. 8149/8150 need it: their quest-complete spells (24105 /
-- 24101, cast by a script we do not have) make the core flag both quests EXPLORATION_OR_EVENT at load, so the objective
-- alone leaves them incomplete. (A local draft had a cast_spell column instead: dropped.)
SET @arpg_c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'arpg_quest_spell_near_credit' AND COLUMN_NAME = 'cast_spell');
SET @arpg_s := IF(@arpg_c = 1, 'ALTER TABLE `arpg_quest_spell_near_credit` DROP COLUMN `cast_spell`', 'SELECT 1');
PREPARE arpg_st FROM @arpg_s;
EXECUTE arpg_st;
DEALLOCATE PREPARE arpg_st;
SET @arpg_c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'arpg_quest_spell_near_credit' AND COLUMN_NAME = 'event_quest');
SET @arpg_s := IF(@arpg_c = 0, 'ALTER TABLE `arpg_quest_spell_near_credit` ADD COLUMN `event_quest` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''quest whose event happens in range (pass 33)'' AFTER `is_object`', 'SELECT 1');
PREPARE arpg_st FROM @arpg_s;
EXECUTE arpg_st;
DEALLOCATE PREPARE arpg_st;

DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` IN (24194, 24195, 96022, 95964);
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `event_quest`, `comment`) VALUES
(24194, 1323, 25, 108639, 1, 8149, '8149 Honoring a Hero: Uther''s Tribute at Uther''s Tomb Statue'),
(24195, 1324, 25, 108644, 1, 8150, '8150 Honoring a Hero: Grom''s Tribute at Grom''s Monument'),
(96022, 209139, 25, 53737, 1, 0, '29377 A Time to Break Down: Dousing Agent at the Stormwind Wickerman'),
(95964, 209140, 25, 53737, 1, 0, '29371 A Time to Lose: Dousing Agent at the Ruins of Lordaeron Wickerman');

DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 29211 Solar Core Destruction (Molten Front daily): the Solar Core (208474) casts 97945 on use, a spell our client data
-- does not have, so nothing happened. SmartAI: using the core gives Solar Core Kill Credit 52950 to the user.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 208474;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 208474 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(208474, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 52950, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Solar Core - On Use - Kill Credit 52950 (29211, ARPG pass 33: its spell 97945 is missing)');

-- Test spots for GM test 84 (a few yards off the objects).
DELETE FROM `arpg_test_spot` WHERE `name` IN ('sw-wickerman', 'uther-tomb');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('sw-wickerman', 0, -9055.0, 380.0, 93.5, 3.14, 'pass 33: Stormwind Wickerman (29377)'),
('uther-tomb', 0, 979.0, -1818.0, 81.0, 3.9, 'pass 33: Uther''s Tomb Statue (8149)');

-- 27846 The Grateful Dead (Day of the Dead, Alliance): the Cheerful Worgen Spirit (46908) had no spawn. Placed at Wowhead's
-- pin in Darnassus' graveyard (z from the gameobject 1.5 yd away; the Night Elf spirit stands 20 yd further), invisible
-- like the other Cheerful spirits (auras of 34479: seen with an Orange Marigold), only during Day of the Dead (event 40).
-- New hand creature guid range 9200200-299 (9200100-199 is full).
INSERT IGNORE INTO `creature_template_addon` (`entry`, `auras`) VALUES (46908, '55848 22650');
DELETE FROM `game_event_creature` WHERE `guid` = 9200200;
DELETE FROM `creature` WHERE `guid` = 9200200;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`,
  `position_z`, `orientation`, `spawntimesecs`) VALUES
(9200200, 46908, 1, 1657, 1657, 1, 65535, 10041.42, 2119.03, 1329.75, 0.6, 300);
INSERT INTO `game_event_creature` (`eventEntry`, `guid`) VALUES (40, 9200200);

-- 29109 Mor'shan Caravan Pick-Up (Northern Barrens): "Speak to Rocco Whipshank" wants credit 52445, which only spell 96566
-- gives and nothing casts it; Rocco (34578) had no script. Opening him now gives the credit (players without the quest get
-- nothing: KilledMonsterCredit only counts an open objective). The ride itself is pass 8's area credit at Dreadmist Peak.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 34578 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 34578 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(34578, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 52445, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Rocco Whipshank - On Gossip Hello - Quest Credit Speak to Rocco (29109, ARPG pass 33)');

-- 25461 Trollin' For Volunteers (Durotar, Echo Isles): Vol'jin's War Drums (54215, spell 75102: dummy, condition = a Troll
-- Citizen target) had no script anywhere (ours, TCPP, TrinityCore). Retail: the citizen is motivated (75086), the player
-- gets "recruited" + a Troll Volunteer follower (75088) that is walked back to Champion Uru'zin (75106 = delivered).
-- APPROX: drumming a Troll Citizen gives "recruited" and the citizen leaves (despawn, normal respawn); with all 5 recruited,
-- coming back within 15 yd of Champion Uru'zin (40253) gives the 5 "delivered" at once (no followers walk along).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 40257 AND `source_type` = 0 AND `id` IN (1, 2);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(40257, 0, 1, 2, 8, 0, 100, 0, 75102, 0, 0, 0, 33, 40257, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Troll Citizen - On Spellhit War Drums - Quest Credit recruited (25461, ARPG pass 33 APPROX)'),
(40257, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Troll Citizen - Linked - Despawn In 1500 ms (ARPG pass 33)');
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 25461;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(40253, 15, 25461, 40260, 252929, 5, '25461 Trollin'' For Volunteers: back at Champion Uru''zin with 5 recruited = 5 delivered (APPROX)');

-- 8149 / 8150 Honoring a Hero keep their "event" special flag (2): the core sets it anyway at load because spells 24105 /
-- 24101 complete them, and the near-credit rows above now mark the event (event_quest) (an earlier local draft cleared it: restore).
UPDATE `quest_template_addon` SET `SpecialFlags` = `SpecialFlags` | 2 WHERE `ID` IN (8149, 8150);

-- 27714 The Day that Deathwing Came: The Real Story (Badlands): Lucien's tale is a scripted ride (grow giant 47080 - summoned
-- by 87737, no caster -, search 5 clouds 87777, find Deathwing 87802; none cast). APPROX like pass 11's Martek (27715):
-- talking to Lucien Tosselwrench (2920) with the quest gives all the story credits (1 + 5 clouds + 1).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 2920 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 2920 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2920, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47080, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello grew large enough'),
(2920, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47097, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello cloud 1'),
(2920, 0, 2, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47097, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello cloud 2'),
(2920, 0, 3, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47097, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello cloud 3'),
(2920, 0, 4, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47097, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello cloud 4'),
(2920, 0, 5, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47097, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello cloud 5'),
(2920, 0, 6, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47103, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27714 Lucien: on hello found Deathwing');
