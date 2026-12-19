-- Upstream sync 2 (2026-12-18, upstream PRs #148-#176): quests both upstream and we fixed. Runs after upstream's
-- sql/updates (apply-sql applies those first) and after our quest passes, so the values here win. Idempotent.
--
-- 26769 Raging River Ride (Barrens): upstream (2026_12_16_01_world_raging_river_ride) makes the boat click summon a
-- real riverboat that Horton steers, and drops the click credit. We keep our quest ride instead (owner 2026-11-29:
-- long vehicle rides become a teleport to the hand-in, 2026_11_29_01_arpg_quest_rides.sql id 90), which needs the
-- old click spell and click credit. Upstream's Horton gossip / riverboat rows stay; nothing summons the boat now.
UPDATE `npc_spellclick_spells` SET `spell_id` = 81265, `cast_flags` = 1 WHERE `npc_entry` = 44057 AND `spell_id` = 82457;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 44057 AND `SourceEntry` = 82457;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 44057;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 44057 AND `source_type` = 0 AND `id` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`,
  `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`,
  `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES (44057, 0, 0, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 33, 44054, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
  'Riverboat - On Spellclick - Give Kill Credit');

-- Kept as both sides have them (no change needed, listed so the next sync knows):
--   28598 Aiming High: upstream's npc_fargo_flintlocke only applies when Fargo 49020 has no AI; ours (pass 11 APPROX,
--     hello credit) sets SmartAI. Owner chose upstream's cannon scene: switched in 2026_12_18_02_arpg_aiming_high_upstream.sql.
--   13892 Leave No Tracks: upstream's Foreman Balsoth credit (panther form) and our area credit both give the credit.
--   28852 Soften them Up: upstream's drake bombing run and our kill credit (pass 26) both count.
--   31490 / 31495 Rank and File: upstream adds Scarlet Guardian 59299 + Sergeant Verdone 59302 to our pass 18 list.
