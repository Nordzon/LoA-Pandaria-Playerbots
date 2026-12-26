-- Upstream sync 2026-12-26 (PRs #177-#332): quests that upstream fixed and our quest passes had already fixed another way.
-- Runs after our older pass files (apply-sql re-applies every file in name order), so the result below is what stays.

-- 32197 / 32199 Sezik Steampot (Krasarang), 13683 Stopping the Rituals (Ashenvale, Ritual Gems) and 32163 / 32166 The Crab
-- (Mound of Dirt): upstream 2026_12_19_22, 2026_12_19_26 and 2026_12_20_01 spawn them at the exact positions. Ours are removed.
DELETE FROM `creature` WHERE `guid` = 9200187 AND `id` = 67536;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9300100 AND 9300111 AND `id` = 194464;
DELETE FROM `gameobject` WHERE `guid` = 9300114 AND `id` = 216163;

-- 31504 Ordnance Disposal (Dread Wastes): upstream 2026_12_20_18 adds 4 Pheromone Mines; our 30 cover the same field.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 5013100 AND 5013103 AND `id` = 214341;

-- 29725 / 29726 / 29733 SI:7 Report (Jade Forest): upstream 2026_12_20_07 plays the reports. Our credits on talking would skip them.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (55282, 55284, 55333);
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` IN (55282, 55284, 55333) AND `AIName` = 'SmartAI';

-- 29727 SI:7 Report, 29894 Spirits of the Water, 29898 Sacred Waters, 30051 The Great Water Hunt: upstream now plays the real
-- event (2026_12_20_07, _06, _02, 2026_12_23_02 + C++). Our "walk past = done" credits would finish them first.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (29727, 29894, 29898, 30051);

-- 31319 Emergency Response: upstream 2026_12_23_09 credits the fireworks itself; ours would count each one twice.
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 125923;

-- 31077 Evie Stormstout and 31022 Kypari Zar (Dread Wastes): upstream 2026_12_22_10 scripts Chen's eulogy and the Sonar Tower
-- defence. Its row for Chen only applies while he has no script, and ours was there first: set it here.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 67138) OR (`source_type` = 1 AND `entryorguid` = 212933);
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_chen_evie_eulogy' WHERE `entry` = 67138;
UPDATE `gameobject_template` SET `AIName` = '', `ScriptName` = 'go_kypari_zar_sonar_towerAI' WHERE `entry` = 212933;

-- 29984 / 29987 / 29989 Unyielding Fists: upstream 2026_12_21_07 brings the strike button and summons its own stacks. Our three
-- standing stacks (one credit per hit) go, and with them the script the summoned ones would run too.
DELETE FROM `creature` WHERE `guid` IN (9200201, 9200202, 9200203) AND `id` IN (56797, 56800, 56801);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (56797, 56800, 56801);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (56797, 56800, 56801);
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` IN (56797, 56800, 56801);

-- 31130 (Jade Forest, Lorewalker Cho 56287): upstream 2026_12_23_13 gives him a C++ script for 29890, which replaces our three
-- credits on talking. They move to the "next to him" table.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 56287;
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 56287;
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 31130;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(56287, 10, 31130, 63140, 0, 1, 'APPROX 31130: at Lorewalker Cho = Trim the Tree'),
(56287, 10, 31130, 63141, 0, 1, 'APPROX 31130: at Lorewalker Cho = Paint the Wall'),
(56287, 10, 31130, 63142, 0, 1, 'APPROX 31130: at Lorewalker Cho = Feed the Birds');
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('jade-cho', 870, -563.0, -2304.0, 18.6, 0, 'sync 3: next to Lorewalker Cho 56287 (31130)');
