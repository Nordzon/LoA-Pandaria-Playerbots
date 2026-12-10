-- q6-classic-quests, pass 2 (2026-12-10, owner asleep): old-world item / spell quests whose credit had no source.
-- Idempotent. Uses the q4 credit tables (World/QuestCredit).

-- 1. Item spells whose server effect (the kill credit) was never scripted: casting gives the credit.
--    13565 Twice Removed (Darkshore): Petrified Root (64306 Call Withered Ent) on a dead Darkscale Scout = 1 of 6 Withered Ents.
--    13910 A New Home (Darkshore): Marvelous Mobile Murloc Manor Maker (65273 Constructing) at Groff's flag = hovel built.
--    29037 'Borrowing' From the Winterfall (Winterspring): Smoked Meat (95994 Feed Wintersaber Cub) = 1 of 6 feedings.
--    29040 Cub's First Toy (Winterspring): Winterspring Cat Toy (96059 Throw Wintersaber Toy) = toy tried out.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (64306, 65273, 95994, 96059);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(64306, 34010, 0, '13565 Twice Removed: Petrified Root on a Darkscale Scout corpse = Withered Ent called'),
(65273, 34349, 0, '13910 A New Home: Murloc Manor Maker used = hovel built'),
(95994, 51700, 0, '29037 Borrowing From the Winterfall: Smoked Meat fed to the cub'),
(96059, 51763, 0, '29040 Cub''s First Toy: Cat Toy thrown');

-- 2. 25057 Clap 'Em In Irons (Southern Barrens): Northwatch Manacles (73387) used within 10 yd of a Taurajo Looter = 1 arrest.
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 73387;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(73387, 37743, 10, 39050, '25057 Clap Em In Irons: Northwatch Manacles on a Taurajo Looter');

DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 3. 13885 In Defense of Darkshore: retail flies you on a hippogryph to protect the animals. On foot: coming within 10 yd of a
--    Grizzled Thistle Bear / Moonstalker / deer with the quest open counts it as protected (once per animal).
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 13885;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(2165, 10, 13885, 34323, 0, '13885 In Defense of Darkshore: Grizzled Thistle Bear protected'),
(2071, 10, 13885, 34325, 0, '13885 In Defense of Darkshore: Moonstalker Matriarch protected'),
(2237, 10, 13885, 34325, 0, '13885 In Defense of Darkshore: Moonstalker Sire protected'),
(883,  10, 13885, 34324, 0, '13885 In Defense of Darkshore: deer protected');

-- 4. 25153 Bael'dun Rescue (Southern Barrens): talking to a Bael'dun Survivor (39218) with the quest open rescues them: credit,
--    then the survivor leaves (despawn, back after its respawn time). Only with the quest taken (conditions below).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 39218 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 39218 AND `source_type` = 0 AND `id` IN (50, 51);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(39218, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 39219, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Bael''dun Survivor - On Gossip Hello - Quest Credit Survivor Rescued (25153)'),
(39218, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bael''dun Survivor - On Gossip Hello - Despawn in 2 s (rescued, 25153)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 39218 AND `SourceId` = 0 AND `SourceGroup` IN (51, 52);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 51, 39218, 0, 0, 9, 0, 25153, 0, 0, 0, 0, 0, '', 'Bael''dun Survivor credit only with 25153 taken'),
(22, 52, 39218, 0, 0, 9, 0, 25153, 0, 0, 0, 0, 0, '', 'Bael''dun Survivor despawn only with 25153 taken');

-- 5. 13683 Stopping the Rituals (Ashenvale): the Ritual Gems (194464, goober; 8 to disturb) had no spawns. 12 spots from Wowhead
--    pins, z from the nearest spawn (<= 4 yd away). Our hand range: gameobject 9300100-9300199.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9300100 AND 9300111;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300100, 194464, 1, 331, 429, 1, 1, 2950.92, -2774.93, 219.68, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300101, 194464, 1, 331, 430, 1, 1, 2789.48, -2947.93, 149.49, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300102, 194464, 1, 331, 429, 1, 1, 2904.79, -2901.80, 200.21, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300103, 194464, 1, 331, 429, 1, 1, 2854.82, -2826.83, 200.12, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300104, 194464, 1, 331, 429, 1, 1, 2862.51, -2890.27, 204.41, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300105, 194464, 1, 331, 430, 1, 1, 2774.10, -3011.37, 154.17, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300106, 194464, 1, 331, 430, 1, 1, 2812.54, -2982.53, 156.08, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300107, 194464, 1, 331, 430, 1, 1, 2739.51, -3074.80, 157.82, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300108, 194464, 1, 331, 430, 1, 1, 2762.57, -2919.10, 146.83, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300109, 194464, 1, 331, 429, 1, 1, 2904.79, -2780.70, 213.69, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300110, 194464, 1, 331, 430, 1, 1, 2704.92, -2965.23, 140.80, 0, 0, 0, 0, 1, 120, 255, 1);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES (9300111, 194464, 1, 331, 430, 1, 1, 2720.29, -2924.87, 141.21, 0, 0, 0, 0, 1, 120, 255, 1);
