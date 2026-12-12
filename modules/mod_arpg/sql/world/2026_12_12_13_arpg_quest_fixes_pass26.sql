-- Quest pass 26 (2026-12-12): two dungeon quests whose credit came from an unscripted vehicle / scene. APPROX: kills count.
-- 28852 Soften them Up (Grim Batol): retail = free a Red Drake and burn 30 troggs + 15 Twilight minions from its back.
-- 30097 Archival Purposes (End Time): retail = slay two Echoes, then Alurmi's Vessel archives them.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (28852, 30097);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(39450, 28852, 51182, 1, '28852 Soften them Up: Trogg Dweller killed (APPROX, no Red Drake)'),
(39890, 28852, 51184, 1, '28852 Soften them Up: Twilight Earthshaper killed (APPROX, no Red Drake)'),
(39873, 28852, 51184, 1, '28852 Soften them Up: Twilight Wyrmcaller killed (APPROX, no Red Drake)'),
(39870, 28852, 51184, 1, '28852 Soften them Up: Twilight Firecatcher killed (APPROX, no Red Drake)'),
(40448, 28852, 51184, 1, '28852 Soften them Up: Twilight Enforcer killed (APPROX, no Red Drake)'),
(40270, 28852, 51184, 1, '28852 Soften them Up: Twilight Thundercaller killed (APPROX, no Red Drake)'),
(40167, 28852, 51184, 1, '28852 Soften them Up: Twilight Beguiler killed (APPROX, no Red Drake)'),
(39962, 28852, 51184, 1, '28852 Soften them Up: Twilight Stormbreaker killed (APPROX, no Red Drake)'),
(41073, 28852, 51184, 1, '28852 Soften them Up: Twilight Armsmaster killed (APPROX, no Red Drake)'),
(40306, 28852, 51184, 1, '28852 Soften them Up: Twilight Armsmaster killed (APPROX, no Red Drake)'),
(39956, 28852, 51184, 1, '28852 Soften them Up: Twilight Enforcer killed (APPROX, no Red Drake)'),
(40268, 28852, 51184, 1, '28852 Soften them Up: Twilight War-Mage killed (APPROX, no Red Drake)'),
(39954, 28852, 51184, 1, '28852 Soften them Up: Twilight Shadow Weaver killed (APPROX, no Red Drake)'),
(54431, 30097, 57855, 1, '30097 Archival Purposes: Echo of Baine killed = archived (APPROX, no Alurmi''s Vessel scene)'),
(54445, 30097, 57855, 1, '30097 Archival Purposes: Echo of Jaina killed = archived (APPROX, no Alurmi''s Vessel scene)'),
(54641, 30097, 57855, 1, '30097 Archival Purposes: Echo of Jaina killed = archived (APPROX, no Alurmi''s Vessel scene)'),
(54123, 30097, 57855, 1, '30097 Archival Purposes: Echo of Sylvanas killed = archived (APPROX, no Alurmi''s Vessel scene)'),
(54544, 30097, 57855, 1, '30097 Archival Purposes: Echo of Tyrande killed = archived (APPROX, no Alurmi''s Vessel scene)');
