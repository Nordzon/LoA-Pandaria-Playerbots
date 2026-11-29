-- Quest 13628 "Got Wood?" (owner 2026-11-29: "did not put me on the Kodo to ride to the Labor camp"): clicking Brutusk only
-- gave the "Brutusk mounted" credit; the ride (vehicle 33386) has no script and no path. Stand-in: the click also teleports
-- you to Gorka at the Warsong Labor Camp, where the quest is handed in. Idempotent.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 33374 AND `source_type` = 0 AND `id` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES (33374, 0, 1, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 62, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 1576.0, -2496.0, 98.2, 4.9,
  'Brutusk - On Spellclick - Teleport to the Warsong Labor Camp (ARPG: the ride has no script)');
