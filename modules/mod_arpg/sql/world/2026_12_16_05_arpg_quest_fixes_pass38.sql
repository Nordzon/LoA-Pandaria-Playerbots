-- Quest pass 38 (2026-12-16): Bixy Buzzsaw dailies (Krasarang, Domination Point), Darnassus Attacked? / Tracking the Thieves,
-- A Kind of Magic. Positions from Wowhead pins, z checked with `.arpg test height`.

-- 1. Bixy Buzzsaw (Chief Fix-It-All, Gearslip's Gusher): three entries, one per daily (32236 Bug Off!, 32237 Precious Resource,
--    32238 Universal Remote-Explode), spawned nowhere and faction 14 (hostile). Faction 83 as the Bilgewater miners around him.
UPDATE `creature_template` SET `faction` = 83 WHERE `entry` IN (67533, 67553, 67554);
DELETE FROM `creature` WHERE `guid` BETWEEN 9200204 AND 9200207;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200204, 67554, 870, 6134, 6371, 1, 1, -1991.67, 1907.29, 0.32, 3.14, 120, 0, 0),    -- Bixy (32236 Bug Off!) by the spider cave
(9200205, 67553, 870, 6134, 6371, 1, 1, -1997.92, 1766.67, 0.47, 0, 120, 0, 0),       -- Bixy (32237 Precious Resource)
(9200206, 67533, 870, 6134, 6371, 1, 1, -1922.92, 1991.67, 10.86, 3.14, 120, 0, 0),   -- Bixy (32238 Universal Remote-Explode)
(9200207, 68651, 1, 0, 0, 1, 1, 9873.92, 1885.42, 1325.02, 3.14, 120, 0, 0);          -- Lady Jaina Proudmoore, Darnassus (32414 / 32460)

-- 32236 Bug Off!: the Hand-Dandy Bug Off Sprayer (93026, quest start item) casts 135224, a dummy at the nearest unit by entry
--    with no target condition. Target condition: Agitated Shale Spider 67759; spraying one in 10 yd gives "Agitated Shale Spiders
--    sprayed" (67641). APPROX: "Shale Shards eradicated" (68653, never spawned anywhere) counts on killing an Agitated Shale Spider.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 135224;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 135224, 0, 0, 31, 0, 3, 67759, 0, 0, 'Bug Off Sprayer targets Agitated Shale Spider (32236)');
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 135224;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `event_quest`, `comment`) VALUES
(135224, 67759, 10, 67641, 0, 0, '32236 Bug Off!: spray an Agitated Shale Spider');
DELETE FROM `arpg_quest_kill_credit` WHERE `creature_entry` = 67759 AND `quest_id` = 32236;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(67759, 32236, 68653, 3, 'APPROX: 32236 Bug Off! Shale Shards (never spawned) - a dead spider counts as 3 shards');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 32237 Precious Resource: "Tighten 8 Faulty Valves in and around Gearslip's Gusher". Faulty Valve 216253 had no spawns; 11 from
--    the Wowhead pins. Using one with the quest gives "Faulty Valve tightened" (67741) and despawns it for 60 s.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9300128 AND 9300138;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(9300128, 216253, 870, 6134, 6371, 1, 1, -1926.04, 2240.10, 3.66, 0, 0, 0, 0, 1, 60, 255, 1),
(9300129, 216253, 870, 6134, 6371, 1, 1, -1913.54, 2207.29, 2.37, 0, 0, 0, 0, 1, 60, 255, 1),
(9300130, 216253, 870, 6134, 6371, 1, 1, -1872.92, 2108.85, 2.50, 0, 0, 0, 0, 1, 60, 255, 1),
(9300131, 216253, 870, 6134, 6371, 1, 1, -1797.92, 1926.04, 1.13, 0, 0, 0, 0, 1, 60, 255, 1),
(9300132, 216253, 870, 6134, 6371, 1, 1, -1832.29, 1916.67, 1.38, 0, 0, 0, 0, 1, 60, 255, 1),
(9300133, 216253, 870, 6134, 6371, 1, 1, -1913.54, 1860.42, 0.41, 0, 0, 0, 0, 1, 60, 255, 1),
(9300134, 216253, 870, 6134, 6371, 1, 1, -1879.17, 1832.29, 0.99, 0, 0, 0, 0, 1, 60, 255, 1),
(9300135, 216253, 870, 6134, 6371, 1, 1, -1832.29, 1827.60, 5.61, 0, 0, 0, 0, 1, 60, 255, 1),
(9300136, 216253, 870, 6134, 6371, 1, 1, -1910.42, 1818.23, 2.22, 0, 0, 0, 0, 1, 60, 255, 1),
(9300137, 216253, 870, 6134, 6371, 1, 1, -1932.29, 1776.04, 3.43, 0, 0, 0, 0, 1, 60, 255, 1),
(9300138, 216253, 870, 6134, 6371, 1, 1, -1935.42, 1747.92, 2.65, 0, 0, 0, 0, 1, 60, 255, 1);
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 216253 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 216253 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(216253, 1, 0, 1, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 67741, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Faulty Valve - On Use - Quest Credit Faulty Valve tightened (32237)'),
(216253, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Faulty Valve - Linked - Despawn (respawns in 60 s)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 216253 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 216253, 1, 0, 9, 0, 32237, 0, 0, 0, 'Faulty Valve credit only with 32237 Precious Resource taken');

-- 32414 Darnassus Attacked? (Lion's Landing, Admiral Taylor): "Speak with Seamus Goldenkicks" for a portal to Darnassus, then
--    find Jaina. Seamus had npcflag 0 (could not be talked to) and no portal; Jaina (ender, also starts 32460) was spawned nowhere
--    and hostile. Seamus gets gossip (the talk credit comes from Arpg.Quest.TalkOnHello) and, with 32414 taken, sends you to
--    Jaina in Darnassus.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 67848;
UPDATE `creature_template` SET `faction` = 1078, `AIName` = 'SmartAI' WHERE `entry` = 68651 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 67848 AND `source_type` = 0 AND `id` = 3;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 68651 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(67848, 0, 3, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 62, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 9862.0, 1885.42, 1325.02, 0, 'Seamus Goldenkicks - On Gossip Hello - Portal to Jaina in Darnassus (32414)'),
-- 32460 Tracking the Thieves: "Track the Thieves of the Bell" (68962) has no source anywhere and no Wowhead mechanics text.
--    APPROX: talking to Jaina with the quest taken gives the credit (retail: follow the arcane trail through Darnassus).
(68651, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 68962, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - On Gossip Hello - Quest Credit Track the Thieves (APPROX, 32460)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND ((`SourceEntry` = 67848 AND `SourceGroup` = 4) OR `SourceEntry` = 68651) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 4, 67848, 0, 0, 9, 0, 32414, 0, 0, 0, 'Seamus portal only with 32414 Darnassus Attacked? taken'),
(22, 1, 68651, 0, 0, 9, 0, 32460, 0, 0, 0, 'Jaina credit only with 32460 Tracking the Thieves taken');

-- 32143 A Kind of Magic (Tinkmaster Overspark): no hand-in anywhere (ours, Wowhead); the next quest 32145 starts elsewhere and
--    ends at Overspark. QUEST_FLAGS_AUTO_SUBMIT: complete it from the quest log once the three Scout-o-Meters are done.
UPDATE `quest_template` SET `Flags` = `Flags` | 0x100000 WHERE `ID` = 32143;

-- Test spot for GM 84: next to Agitated Shale Spider guid 580465 (stands still).
DELETE FROM `arpg_test_spot` WHERE `name` = 'bugoff-spider';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('bugoff-spider', 870, -2078.6, 1915.5, 3.4, 3.14, 'quest pass 38: 4 yd from Agitated Shale Spider 580465, 32236 Bug Off!');

-- 32326 Insertion (Horde, General Nazgrim, Domination Point): "Take the portal to Darnassus" (69046, only from the portal spells
--    134079 / 135109, portal never spawned) and hand in to Fanlyr Silverthorn (68077, spawned nowhere, hostile).
--    APPROX: talking to Nazgrim with the quest counts as the portal and sends you to Darnassus, where Fanlyr stands (faction 35:
--    the sentinels leave him alone; you sneak in as on retail).
UPDATE `creature_template` SET `faction` = 35, `npcflag` = `npcflag` | 2 WHERE `entry` = 68077;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 67939 AND `AIName` = '' AND `ScriptName` = '';
DELETE FROM `creature` WHERE `guid` BETWEEN 9200208 AND 9200213;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200208, 68077, 1, 0, 0, 1, 1, 9866.08, 1885.42, 1325.02, 0, 120, 0, 0),          -- Fanlyr Silverthorn, Darnassus (32326 ender)
-- 32330 What's in the Box? (Horde, Lor'themar Theron 16802): Aethas, Rommath, the Concentrated Sha, the Arcanis Mechanica and
--    the ender Lor'themar 68084 were spawned nowhere (all faction 14). Spawned at the Wowhead pins in Silvermoon (z as the spawn
--    next to each pin: upper floor 19.8, lower floor -8 / -9). "Speak with" Aethas / Rommath = gossip credit; the Sha is a
--    plain kill (faction 7: guards leave it alone, it does not attack first); the Mechanica is a talk-to (Arpg.Quest.TalkOnHello).
(9200209, 68084, 530, 0, 0, 1, 1, 9851.98, -7505.60, 19.75, 4.71, 120, 0, 0),      -- Lor'themar Theron (32330 ender)
(9200210, 68086, 530, 0, 0, 1, 1, 9850.36, -7515.29, -7.97, 0, 120, 0, 0),         -- Archmage Aethas Sunreaver
(9200211, 68085, 530, 0, 0, 1, 1, 9853.59, -7522.56, -9.16, 1.57, 120, 0, 0),      -- Grand Magister Rommath
(9200212, 68259, 530, 0, 0, 1, 1, 9858.43, -7524.98, -9.16, 3.14, 60, 0, 0),       -- Concentrated Sha (contain = kill)
(9200213, 68430, 530, 0, 0, 1, 1, 9887.47, -7445.03, 18.43, 0, 120, 0, 0);         -- Arcanis Mechanica
UPDATE `creature_template` SET `faction` = 1602 WHERE `entry` IN (68084, 68085, 68086) AND `faction` = 14;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (68085, 68086, 68430);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (68085, 68086) AND `ScriptName` = '';
UPDATE `creature_template` SET `faction` = 7 WHERE `entry` = 68259 AND `faction` = 14;
UPDATE `creature_template` SET `faction` = 35 WHERE `entry` = 68430 AND `faction` = 14;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (67939, 68085, 68086) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(67939, 0, 0, 1, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 69046, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'General Nazgrim - On Gossip Hello - Quest Credit Portal to Darnassus (APPROX, 32326)'),
(67939, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 62, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 9862.0, 1885.42, 1325.02, 0, 'General Nazgrim - Linked - Teleport to Fanlyr in Darnassus (32326)'),
(68086, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 68086, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Archmage Aethas Sunreaver - On Gossip Hello - Quest Credit Speak with Aethas (32330)'),
(68085, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 68085, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Grand Magister Rommath - On Gossip Hello - Quest Credit Speak with Rommath (32330)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (67939, 68085, 68086) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 67939, 0, 0, 9, 0, 32326, 0, 0, 0, 'Nazgrim portal only with 32326 Insertion taken'),
(22, 1, 68086, 0, 0, 9, 0, 32330, 0, 0, 0, 'Aethas credit only with 32330 taken'),
(22, 1, 68085, 0, 0, 9, 0, 32330, 0, 0, 0, 'Rommath credit only with 32330 taken');
-- 32326 hand-in link from Wowhead (ender Fanlyr Silverthorn); 32330's ender link (68084) exists.
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES (68077, 32326);

-- 32816 Path of the Last Emperor (Kun-Lai, Seer Hao Pham Roo): retail climbs the mountain with the Seer, using five Rope
--    Anchors (70981 ... 71196, credits from scripted rope spells, no spawn data anywhere). Wowhead's second Seer pin is the
--    summit (3490, 2111, 1084) where Lorewalker Cho stands (single spawn). APPROX: reaching Cho with the quest gives all five.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 32816;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(60795, 20, 32816, 70981, 0, 1, 'APPROX: 32816 Path of the Last Emperor: summit (Lorewalker Cho) reached = First Anchor'),
(60795, 20, 32816, 71162, 0, 1, 'APPROX: 32816 Path of the Last Emperor: summit reached = Second Anchor'),
(60795, 20, 32816, 71171, 0, 1, 'APPROX: 32816 Path of the Last Emperor: summit reached = Third Anchor'),
(60795, 20, 32816, 71194, 0, 1, 'APPROX: 32816 Path of the Last Emperor: summit reached = Fourth Anchor'),
(60795, 20, 32816, 71196, 0, 1, 'APPROX: 32816 Path of the Last Emperor: summit reached = Final Anchor');
DELETE FROM `arpg_test_spot` WHERE `name` = 'emperor-summit';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('emperor-summit', 870, 3490.5, 2105.0, 1084.2, 0, 'quest pass 38: next to Lorewalker Cho on the Kun-Lai summit, 32816');
