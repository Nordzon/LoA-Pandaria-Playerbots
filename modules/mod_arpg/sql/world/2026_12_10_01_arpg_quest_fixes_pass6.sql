-- q4-pandaria-quests, quest pass 6 (2026-12-10, owner asleep): simplified versions of scripted quests.
-- Idempotent. Needs the pass-6 build (arpg_quest_kill_credit is read by World/QuestCredit; "speak to" credit on hello is the
-- ArpgHooks::TalkOnHello hook, Arpg.Quest.TalkOnHello).

-- 1. Kills that stand in for a vehicle scene: killing `creature_entry` gives `amount` x `credit_entry` while `quest_id` is open
--    (killer + group members within 100 yd).
CREATE TABLE IF NOT EXISTS `arpg_quest_kill_credit` (
  `creature_entry` INT UNSIGNED NOT NULL, `quest_id` INT UNSIGNED NOT NULL, `credit_entry` INT UNSIGNED NOT NULL,
  `amount` TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'credits per kill',
  `comment` VARCHAR(128) NOT NULL DEFAULT '', PRIMARY KEY (`creature_entry`, `quest_id`, `credit_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--    31211 The Poisoned Mind / 31216 Dark Skies (Dread Wastes, Xaril the Poisoned Mind): retail flies you on Xaril's back to kill
--    200 mantid and 3 kunchong (the scene's mantid 63613 / 63615 ... have no spawns). On foot: every Dread Wastes mantid kill
--    counts 5 (40 kills), every grown kunchong / Dread Behemoth kill 1. "Speak to Xaril" = opening him (TalkOnHello hook).
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (31211, 31216);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`)
SELECT m.entry, q.quest, 63613, 5, CONCAT(q.quest, ' ', q.title, ': mantid ', m.entry, ' = 5 Mantid slain')
FROM (SELECT 63972 AS entry UNION ALL SELECT 63973 UNION ALL SELECT 64831 UNION ALL SELECT 65573 UNION ALL SELECT 64973
      UNION ALL SELECT 66789 UNION ALL SELECT 64971 UNION ALL SELECT 66788 UNION ALL SELECT 66790 UNION ALL SELECT 62582
      UNION ALL SELECT 65575 UNION ALL SELECT 63176 UNION ALL SELECT 62756 UNION ALL SELECT 62758 UNION ALL SELECT 63257
      UNION ALL SELECT 62814 UNION ALL SELECT 63206 UNION ALL SELECT 64622 UNION ALL SELECT 62680 UNION ALL SELECT 62755
      UNION ALL SELECT 62813 UNION ALL SELECT 65787 UNION ALL SELECT 66465 UNION ALL SELECT 62754 UNION ALL SELECT 67035
      UNION ALL SELECT 62757 UNION ALL SELECT 65584 UNION ALL SELECT 67034 UNION ALL SELECT 65685 UNION ALL SELECT 65646
      UNION ALL SELECT 65273 UNION ALL SELECT 65551 UNION ALL SELECT 65274 UNION ALL SELECT 62748 UNION ALL SELECT 63294
      UNION ALL SELECT 62686 UNION ALL SELECT 67030 UNION ALL SELECT 63976) m
CROSS JOIN (SELECT 31211 AS quest, 'The Poisoned Mind' AS title UNION ALL SELECT 31216, 'Dark Skies') q;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`)
SELECT k.entry, q.quest, 63625, 1, CONCAT(q.quest, ' ', q.title, ': kunchong ', k.entry, ' = Kunchong slain')
FROM (SELECT 64717 AS entry UNION ALL SELECT 64485 UNION ALL SELECT 65632 UNION ALL SELECT 67036 UNION ALL SELECT 65582
      UNION ALL SELECT 67039 UNION ALL SELECT 63728) k
CROSS JOIN (SELECT 31211 AS quest, 'The Poisoned Mind' AS title UNION ALL SELECT 31216, 'Dark Skies') q;

-- 2. 31084 Bind the Glamour (Dread Wastes): talking to Chief Rikkitun (62771, giver + ender) with the quest open = he enchants
--    the Forked Blade (63119). Retail: a short scripted ritual.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 62771 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 62771 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(62771, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 63119, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chief Rikkitun - On Gossip Hello - Quest Credit Enchant Dagger (31084)');

-- 3. 31085 Fires and Fears of Old (Dread Wastes): the Ruining Fork (item 84771, dummy spell 123226) used within 20 yd of
--    Iyyokuk the Lucid (65305, spawned where Wowhead pins him) = "Use Ruining Fork" (63107); the escape event is not scripted,
--    so the same use gives "Protect Iyyokuk" (63108).
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 123226;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(123226, 65305, 20, 63107, '31085 Fires and Fears of Old: Ruining Fork near Iyyokuk');
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 123226;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(123226, 63108, 0, '31085 Fires and Fears of Old: Ruining Fork used = Iyyokuk escapes (event not scripted)');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 4. 29912 The Fabulous Miss Fanny (Valley of the Four Winds): retail launches the turnip / watermelon / tofu from Miss Fanny
--    onto Thunderfoot Ranch (a cannon scene). Talking to Miss Fanny (59857; gossip flag added, she had none) with the quest open
--    launches all three.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 59857 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 59857 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(59857, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 56230, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Miss Fanny - On Gossip Hello - Quest Credit pink turnip (29912)'),
(59857, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 56229, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Miss Fanny - On Gossip Hello - Quest Credit watermelon (29912)'),
(59857, 0, 2, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 55375, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Miss Fanny - On Gossip Hello - Quest Credit tofu (29912)');

-- 5. 31130 A Visit with Lorewalker Cho (Jade Forest): retail plays phased chores at Cho's house (trim the tree, paint the wall,
--    feed the birds). Talking to Lorewalker Cho at the house (56287, the ender) with the quest open does the three chores.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 56287 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 56287 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(56287, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 63140, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lorewalker Cho - On Gossip Hello - Quest Credit Trim Tree (31130)'),
(56287, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 63141, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lorewalker Cho - On Gossip Hello - Quest Credit Paint Wall (31130)'),
(56287, 0, 2, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 63142, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lorewalker Cho - On Gossip Hello - Quest Credit Feed Birds (31130)');

-- 6. 31190 The Mariner's Revenge (Dread Wastes, Captain "Soggy" Su-Dao): retail lends the Mist-Hopper Jr. harpoon boat to shoot
--    Jiao's weak points 20 times each. The boat is not scripted: Jiao (63330, sea serpent off Soggy's Gamble, was friendly 35)
--    becomes hostile, and killing it gives all 80 hits.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 63330;
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 31190;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(63330, 31190, 64222, 20, '31190 The Mariner''s Revenge: Jiao killed = 20 Bow Hits'),
(63330, 31190, 64228, 20, '31190 The Mariner''s Revenge: Jiao killed = 20 Port Side Hits'),
(63330, 31190, 64229, 20, '31190 The Mariner''s Revenge: Jiao killed = 20 Starboard Side Hits'),
(63330, 31190, 64230, 20, '31190 The Mariner''s Revenge: Jiao killed = 20 Stern Hits');
