-- Quest pass 58, second follow-up: 12069 Return of the High Chief. Idempotent.
-- Jump to a position (action 97) with target type 8 finds nobody to jump in this core, so the Under-King stayed on his ledge. Target 1 (self)
-- jumps to the row's x, y, z. The other four rows: Har'koa's Kitten 28665, Tobias Mistmantle 38507.
UPDATE `smart_scripts` SET `target_type` = 1 WHERE `action_type` = 97 AND `target_type` = 8;
-- 76 yd through the air: 2.5 s, so that his new home (4 s later) is where he landed
UPDATE `smart_scripts` SET `action_param1` = 30 WHERE `entryorguid` = 2660800 AND `source_type` = 9 AND `id` = 0;
-- A fight that broke off left him and Roanauk at their last spot without a way to start again: now everyone goes and is back after about 50 s.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (26608, 26654, 26772) AND `id` BETWEEN 20 AND 24;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `action_type`, `action_param1`,
  `action_param2`, `target_type`, `target_param1`, `target_param3`, `comment`) VALUES
(26608, 0, 20, 0, 11, 0, 100, 116, 20, 0, 1, 0, 0, 'Under-King - spawn - short corpse time'),
(26608, 0, 21, 0, 7, 0, 100, 41, 3000, 0, 1, 0, 0, 'Under-King - fight broken off - start over'),
(26654, 0, 20, 0, 11, 0, 100, 116, 20, 0, 1, 0, 0, 'Roanauk - spawn - short corpse time'),
(26654, 0, 21, 22, 7, 2, 100, 45, 1, 1, 9, 26772, 200, 'Roanauk - fight broken off - warriors leave'),
(26654, 0, 22, 0, 61, 0, 100, 41, 3000, 0, 1, 0, 0, 'Roanauk - fight broken off - start over'),
(26772, 0, 20, 0, 11, 0, 100, 116, 20, 0, 1, 0, 0, 'Icemist Warrior - spawn - short corpse time');
DELETE FROM `arpg_named_quest_mob` WHERE `entry` = 26772;
INSERT INTO `arpg_named_quest_mob` (`entry`, `spawns`, `name`) VALUES (26772, 12, 'Icemist Warrior');
