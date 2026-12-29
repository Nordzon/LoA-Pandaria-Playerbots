-- Upstream sync 5 (2026-12-29, 43 commits to cff491a7): quests that upstream fixed and our quest passes had already fixed another
-- way. Runs after our older pass files (apply-sql re-applies every file in name order), so the result below is what stays.

-- 9977 The Ring of Blood: The Final Challenge: upstream's revive (2026_12_27_16) builds on the original rows, ours (pass 55) had
-- changed ids 10, 16 and 21. Back to upstream's rows. Kept from ours: at home again he is unkillable below 1 health (id 21), so a
-- new challenger gets both rounds after a lost fight.
UPDATE `smart_scripts` SET `link` = 11, `event_param2` = 1, `action_type` = 28, `action_param1` = 0, `comment` = 'Mogor - Between 0-1% Health - Remove All Auras'
  WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` = 10;
UPDATE `smart_scripts` SET `link` = 21 WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` = 16;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` = 21;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(18069, 0, 21, 0, 61, 100, 42, 1, 1, 'Mogor - Linked To Id 16 - Set Invincibility Hp 1 (a new challenger gets both rounds)');

-- 29930 What's Mined Is Yours (Jade Forest): upstream 2026_12_27_17 has the real jade cart ride. Our credit for walking into
-- Emperor's Omen (pass 5) would finish it without the ride.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` = 29930;

-- 30827 What Lies Beneath (Kun-Lai / Townlong): upstream 2026_12_27_18 plays Yalia's ritual (npc_yalia_sagewhisper). Our credits
-- for talking to her (pass 35) go.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 60864 AND `source_type` = 0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 60864 AND `SourceId` = 0;
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 60864 AND `ScriptName` = 'npc_yalia_sagewhisper';
