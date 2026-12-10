-- q6-classic-quests, pass 1 (2026-12-10, owner asleep): old-world quests whose credit spell had no source.
-- Idempotent. Uses the q4 credit tables (area / pass / kill credit, World/QuestCredit).

-- 1. Area credits: entering the area with the quest open.
--    13892 Leave No Tracks / 13948 Stepping Up Surveillance (Darkshore): retail sneaks you in as a panther (Panther Figurine) to
--    spy on the Twilight's Hammer; reaching The Master's Glaive (area 449) is the surveillance.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (13892, 13948);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(449, 13892, 34410, '13892 Leave No Tracks: reach The Master''s Glaive (no panther disguise)'),
(449, 13948, 34411, '13948 Stepping Up Surveillance: reach The Master''s Glaive (no panther disguise)');

-- 2. Kill credits (arpg_quest_kill_credit).
--    13850 Toxic Tolerance (Un'Goro): retail counts being splashed by Venomhide blood (their poison proc on you); each Venomhide
--      Ravasaur kill counts 2 of the 20.
--    13900 The Offering to Azshara (Azshara): killing a Darkscale Priestess stops the offering.
--    26937 When Death is Not Enough (Hillsbrad): the Val'kyr conversion is not scripted; an Alliance Laborer kill counts.
--    27097 Rise, Forsaken (Silverpine, Fenris Isle): a Hillsbrad Refugee kill raises one Forsaken.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (13850, 13900, 26937, 27097);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(6508,  13850, 34157, 2, '13850 Toxic Tolerance: Venomhide Ravasaur killed = 2 splashes'),
(34415, 13900, 51314, 1, '13900 The Offering to Azshara: Darkscale Priestess killed'),
(44433, 26937, 45089, 1, '26937 When Death is Not Enough: Alliance Laborer killed and converted'),
(45047, 26937, 45089, 1, '26937 When Death is Not Enough: Alliance Laborer killed and converted'),
(44966, 27097, 44953, 1, '27097 Rise, Forsaken: Hillsbrad Refugee killed = Forsaken raised'),
(44954, 27097, 44953, 1, '27097 Rise, Forsaken: Hillsbrad Refugee killed = Forsaken raised');

-- 3. Pass credits: 24747 Sabotage! (Southern Barrens, Bael'dun): reaching a Dwarven Artillery Shell (38109 / 38190) sabotages it;
--    the escape ride is not scripted, so the same visit gives "Get Out of There!".
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 24747;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(38109, 8, 24747, 38250, 0, '24747 Sabotage!: at the artillery shell'),
(38109, 8, 24747, 38251, 0, '24747 Sabotage!: escape (not scripted)'),
(38190, 8, 24747, 38250, 0, '24747 Sabotage!: at the artillery shell'),
(38190, 8, 24747, 38251, 0, '24747 Sabotage!: escape (not scripted)');

-- 4. Gossip credits.
--    24577 Desolation Hold Inspection (Southern Barrens): retail rides you in on a kodo; talking to Warlord Gar'dul (37811, giver
--      of the next quest) informs him.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 37811 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 37811 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(37811, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 37816, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Gar''dul - On Gossip Hello - Quest Credit Gar''dul Notified (24577)');
--    14191 Furien's Footsteps / 14354 Elune's Gifts (Azshara, Sargeron): the Cup of Elune (195438, quest-giver object) is the
--      Sanctuary ruins' relic; opening it gives "Elune's Sanctuary Ruins Visited" / "Cup of Elune Visited" (35366), whose
--      credit spell 67344 had no source.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 195438 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 195438 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(195438, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 35366, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Cup of Elune - On Gossip Hello - Quest Credit Sanctuary / Cup visited (14191, 14354)');
