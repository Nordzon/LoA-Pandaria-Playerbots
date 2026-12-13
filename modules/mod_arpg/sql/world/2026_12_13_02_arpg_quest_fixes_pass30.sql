-- Quest pass 30 (owner 2026-12-13, Badlands): 27898 Rheastrasza's Gift - "Wait for Rhea to retrieve the egg" (credit
-- 46654 = Rhea). Rhea's SmartAI only credits her earlier quest 27769, so accepting 27898 gave nothing and the quest
-- (AUTO_SUBMIT: completed from the log / tracker popup) could never finish. APPROX: the credit comes right on
-- accepting, instead of Rhea's flight to the Hidden Clutch. Next: 27930 Devastation ends at Rhea's Final Note (206504). Idempotent.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 46654 AND `source_type` = 0 AND `id` IN (3, 4);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(46654, 0, 3, 0, 19, 0, 100, 0, 27898, 0, 0, 0, 33, 46654, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
 'ARPG pass 30: on accepted 27898 Rheastrasza''s Gift - quest credit Wait for Rhea (invoker)');
