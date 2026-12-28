-- mod_arpg quest pass 55: The Ring of Blood: The Final Challenge (9977), Mogor (18069) never got up from his feigned death (owner
-- 2026-12-28). Feigning drops the fight, he evaded, a feigned creature cannot walk home, and an evading creature's script stands
-- still: the revive list never ran. No evade from the fall until he fights again (action 117). His Revive Self (32343) is a dummy,
-- so Full Heal (17683) gives him his health for the second round. Idempotent.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` IN (20, 21);
UPDATE `smart_scripts` SET `action_type` = 117, `action_param1` = 1, `link` = 20, `comment` = 'Mogor - Between 0-1% Health - Disable Evade'
  WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` = 10;
UPDATE `smart_scripts` SET `link` = 21 WHERE `entryorguid` = 18069 AND `source_type` = 0 AND `id` = 16;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(18069, 0, 20, 11, 61, 100, 28, 0, 1, 'Mogor - Linked To Id 10 - Remove All Auras'),
(18069, 0, 21, 0, 61, 100, 42, 1, 1, 'Mogor - Linked To Id 16 - Set Invincibility Hp 1 (a new challenger gets both rounds)');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 1806901 AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(1806901, 9, 0, 0, 100, 5000, 5000, 11, 32343, 2, 1, 0, 'Mogor - On Script - Cast Revive Self'),
(1806901, 9, 1, 0, 100, 2000, 2000, 11, 17683, 2, 1, 0, 'Mogor - On Script - Cast Full Heal'),
(1806901, 9, 2, 0, 100, 0, 0, 42, 0, 0, 1, 0, 'Mogor - On Script - Set Invincibility Hp 0'),
(1806901, 9, 3, 0, 100, 0, 0, 28, 114371, 0, 1, 0, 'Mogor - On Script - Remove Aura Permanent Feign Death'),
(1806901, 9, 4, 0, 100, 0, 0, 1, 5, 0, 1, 0, 'Mogor - On Script - Say Line 5'),
(1806901, 9, 5, 0, 100, 1000, 1000, 49, 0, 0, 21, 30, 'Mogor - On Script - Attack Start'),
(1806901, 9, 6, 0, 100, 0, 0, 117, 0, 0, 1, 0, 'Mogor - On Script - Enable Evade');
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('nagrand-ring', 530, -716.5, 7925.0, 59.5, 1.5, 'Ring of Blood, Nagrand: next to Mogor (18069) and Gurgthock (18471)'),
('nagrand-altruis', 530, -1545.5, 8784.5, 35.2, 0.5, 'next to Altruis the Sufferer (18417), Nagrand');
