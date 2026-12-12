-- Quest pass 18 (2026-12-12): kill credits TrinityCore (TDB 12.1 creature_template.KillCredit1) has and we lacked, only where
-- the quest really is "kill N of these" (rescue / inspire quests with the same kind of credit are left to their scripts).
-- Idempotent: sets the column to TDB's value.

-- 31490 / 31495 Rank and File (Scarlet Halls): "50 Scarlet Crusaders slain" - every Scarlet Halls crusader counts.
UPDATE `creature_template` SET `KillCredit1` = 64964 WHERE `entry` IN (58632, 58676, 58683, 58684, 58685, 58756, 58898, 58998,
  59150, 59175, 59191, 59240, 59241, 59293, 59303, 59372, 59373) AND `KillCredit1` = 0;
-- 26075 The Turd Problem (Stonetalon): the Pridewing Patriarch counts as a Pridewing Wyvern.
UPDATE `creature_template` SET `KillCredit1` = 4012 WHERE `entry` = 4015 AND `KillCredit1` = 0;
-- 8537 Secret Communication (Silithus): the three summoned Templars count for the Twilight Templar credit.
UPDATE `creature_template` SET `KillCredit1` = 15209 WHERE `entry` IN (15211, 15212, 15307) AND `KillCredit1` = 0;
-- 7461 / 27110 The Madness Within / Tortheldrin (Dire Maul): the Winter Veil Prince Tortheldrin counts.
UPDATE `creature_template` SET `KillCredit1` = 11486 WHERE `entry` = 15774 AND `KillCredit1` = 0;
-- 30287 / 31293 Mogu Make Poor House Guests (Vale): this Shao-Tien Subjugator counts like its two twins (64192, 64201).
UPDATE `creature_template` SET `KillCredit1` = 63948 WHERE `entry` = 63947 AND `KillCredit1` = 0;
UPDATE `creature_template` SET `KillCredit2` = 63948 WHERE `entry` = 463947 AND `KillCredit2` = 0;  -- its Champion copy

-- APPROX: 30271 Sha Can Awe (Krasarang, Crane Wing): retail "kill sha near 10 Hopeless Monks or Acolytes"; the inspire credit
-- 59297 had no source. Here every Haunt / Incarnation of Despair killed while on the quest counts (they stand among the monks).
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 30271;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(59236, 30271, 59297, 1, '30271 Sha Can Awe: Haunt of Despair killed = a monk inspired (APPROX)'),
(59542, 30271, 59297, 1, '30271 Sha Can Awe: Haunt of Despair killed = a monk inspired (APPROX)'),
(65872, 30271, 59297, 1, '30271 Sha Can Awe: Incarnation of Despair killed = a monk inspired (APPROX)');

-- APPROX: 32220 / 32526 Soul Surrender (Isle of Thunder, crypts): "save 6 Sunreaver / Silver Covenant Scouts"; the rescue
-- credit 69426 had no source (TDB has none either). Here: talk to a captive scout (69265 / 69444, 7-8 each in the crypts)
-- while on the quest = rescued, the scout leaves (despawn, respawns as usual).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` IN (69265, 69444);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (69265, 69444) AND `id` IN (50, 51);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`,
  `target_y`, `target_z`, `target_o`, `comment`) VALUES
(69265, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 69426, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32220 Soul Surrender: hello = scout rescued'),
(69265, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32220 Soul Surrender: rescued scout leaves'),
(69444, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 69426, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32526 Soul Surrender: hello = scout rescued'),
(69444, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'APPROX 32526 Soul Surrender: rescued scout leaves');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (69265, 69444) AND `SourceGroup` IN (51, 52);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 51, 69265, 0, 0, 9, 0, 32220, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 51, 69265, 0, 1, 9, 0, 32526, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 52, 69265, 0, 0, 9, 0, 32220, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 52, 69265, 0, 1, 9, 0, 32526, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 51, 69444, 0, 0, 9, 0, 32220, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 51, 69444, 0, 1, 9, 0, 32526, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 52, 69444, 0, 0, 9, 0, 32220, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)'),
(22, 52, 69444, 0, 1, 9, 0, 32526, 0, 0, 0, 0, 0, '', 'ARPG Soul Surrender: quest taken (either side)');

-- Hand-ins from TDB 12.1 that pass 17 missed (it only linked hand-ins of quests that already had a giver before its own
-- giver links): pet-battle trainer quests, Krasarang Landfall dailies, Heroic Deeds, Proving Grounds, Noodle Time.
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(7944, 3630),
(37120, 24912),
(63014, 31308),
(63014, 31309),
(63014, 31550),
(63070, 31555),
(63077, 31569),
(63061, 31570),
(63061, 31571),
(63061, 31572),
(63080, 31579),
(63080, 31580),
(63080, 31581),
(63083, 31584),
(63086, 31585),
(63086, 31586),
(63086, 31587),
(63626, 31588),
(63626, 31589),
(63626, 31590),
(63596, 31591),
(63596, 31592),
(63596, 31593),
(66733, 31954),
(63596, 32008),
(63626, 32009),
(67618, 32123),
(67402, 32130),
(67402, 32131),
(67628, 32132),
(67402, 32134),
(67444, 32144),
(67976, 32145),
(67631, 32148),
(67630, 32149),
(67630, 32150),
(67631, 32151),
(67631, 32152),
(67631, 32153),
(67444, 32156),
(68182, 32158),
(67608, 32214),
(67608, 32221),
(64572, 32428),
(64582, 32428),
(68464, 32440),
(68166, 32446),
(64572, 32603),
(64582, 32603),
(64572, 32604),
(64582, 32604),
(63596, 32863),
(63626, 32863),
(64572, 32863),
(64582, 32863),
(64572, 32868),
(64582, 32868),
(64572, 32869),
(64582, 32869),
(64101, 32900),
(66998, 32901),
(73082, 33136),
(64231, 33146),
(61636, 33248),
(61636, 33249),
(64231, 33358);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (7944, 37120, 61636, 63014, 63061, 63070, 63077, 63080, 63083, 63086, 63596, 63626, 64101, 64231, 64572, 64582, 66733, 66998, 67402, 67444, 67608, 67618, 67628, 67630, 67631, 67976, 68166, 68182, 68464, 73082);

-- 32161-32166 Beastmaster's Hunt (Krasarang Landfall dailies): the hand-in Mounds of Dirt were not spawned (Wowhead pins,
-- z = terrain) and the hunted items had no drop (Wowhead "dropped by"; quest-only drops).
DELETE FROM `gameobject` WHERE `guid` IN (9300112, 9300113, 9300114);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(9300112, 216161, 870, 6134, 6004, 1, 1, -2047.92, 1110.42, 4.02, 0, 0, 0, 0, 1, 120, 255, 1),   -- The Crane
(9300113, 216162, 870, 6134, 6019, 1, 1, -1291.67, 2338.54, 31.76, 0, 0, 0, 0, 1, 120, 255, 1),  -- The Tiger
(9300114, 216163, 870, 6134, 6008, 1, 1, -1319.79, 201.04, 17.96, 0, 0, 0, 0, 1, 120, 255, 1);   -- The Crab
UPDATE `creature_template` SET `lootid` = `entry` WHERE `entry` IN (60616, 67285, 68061) AND `lootid` = 0;
DELETE FROM `creature_loot_template` WHERE (`entry`, `item`) IN ((60616, 91814), (59763, 91815), (66549, 91816), (66587, 91816),
  (66595, 91816), (60358, 91817), (67285, 93179), (68061, 92708));
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(60616, 91814, -50, 'REGULAR', 0, 1, 1),   -- Child of Chi-Ji: Pristine Golden Crownfeather (Beastmaster's Hunt: The Crane, 5)
(59763, 91815, -35, 'REGULAR', 0, 1, 1),   -- Great Crane: Pristine Jet Crownfeather (The Crane, 1)
(66549, 91816, -75, 'REGULAR', 0, 1, 2),   -- Wasteland Yak: Unbruised Yak Haunch (The Tiger, 25)
(66587, 91816, -100, 'REGULAR', 0, 2, 4),  -- Pengsong
(66595, 91816, -75, 'REGULAR', 0, 1, 2),   -- Wasteland Calf
(60358, 91817, -75, 'REGULAR', 0, 1, 2),   -- Unga Villager: Funky Rotten Fish (The Crab, 30)
(67285, 93179, -75, 'REGULAR', 0, 1, 2),   -- Jungle Shredder: Scrap Metal (32446 Dis-Assembly Required, 6)
(68061, 92708, -100, 'REGULAR', 0, 1, 1);  -- Spirit Trap: Spirit Trap (32342, 3)
