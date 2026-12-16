-- Upstream sync 2026-12-17: quests that upstream fixed and our quest passes had already fixed another way.
-- Runs after our older pass files (apply-sql re-applies every file in name order), so the result below is what stays.

-- 32236 Bug Off! (Krasarang): upstream 2026_11_29_01 spawns Bixy Buzzsaw at Oregrind's Dig (guid 5320012); our pass 38 already
-- has her by the spider cave where the daily is done (guid 9200204). Keep ours, drop the duplicate.
DELETE FROM `creature` WHERE `guid` = 5320012 AND `id` = 67554;

-- 25587 Gimme Shelter! (Kelp'thar): upstream 2026_12_13_03 restores the real event (scout the air pocket, then signal
-- Adarrah at the cave mouth). Our pass 8 stand-in (reaching Smuggler's Scar = signal) would skip the scouting: removed.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` = 25587;

-- 25514 Breaking the Bonds (Mount Hyjal): upstream 2026_12_13_00 retargets the second rod's chain and credits on activation.
-- Our pass 8 row (credit on use, same id 1) is replaced by upstream's.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 202955 AND `source_type` = 1 AND `id` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `event_type`, `event_param1`, `action_type`, `action_param1`,
    `target_type`, `comment`)
VALUES (202955, 1, 1, 70, 2, 33, 40545, 7, 'Rod of Subjugation - On activation - Credit second rod to invoker');
