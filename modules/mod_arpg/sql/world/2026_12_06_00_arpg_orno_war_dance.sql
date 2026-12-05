-- Quest 24540 "War Dance" (owner 2026-12-06): Orno Grimtotem kept fighting at 1 hp after his "had enough" moment - the
-- player's damage over time (warlock DoTs) pulled him straight back into combat after Combat Stop. When he gives up he now
-- also clears every aura on himself (link 9 -> 22: Remove All Auras on self), then walks off as scripted. Idempotent.
UPDATE `smart_scripts` SET `link` = 22 WHERE `entryorguid` = 36931 AND `source_type` = 0 AND `id` = 9;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 36931 AND `source_type` = 0 AND `id` = 22;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(36931, 0, 22, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
 'Orno Grimtotem - Linked To Id 9 - Remove All Auras (ARPG: DoTs kept him in combat)');
