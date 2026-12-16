-- Quest pass 36 (2026-12-16, unattended). Idempotent.
--
-- APPROX: 26388 Twilight Skies (Horde, Azshara -> Twilight Highlands). Retail: wait at the Southern Rocketway tower for
-- Captain Krazz's zeppelin, ride with the air fleet (Twilight Skies Quest Tracker 42977 credited by the flight script we
-- do not have) and land at Admiral Stonefist outside Dragonmaw Port. Here: talking to Friz Groundspin (50367) with the
-- quest gives the credit and teleports you next to Admiral Stonefist (42978), who takes the quest. No flight.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 50367 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 50367 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(50367, 0, 0, 1, 64, 0, 100, 0, 0, 0, 0, 0, 33, 42977, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Friz Groundspin - On Gossip Hello - Accompany the Air Fleet credit (APPROX 26388)'),
(50367, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 62, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, -3905.0, -6783.5, 10.6, 3.9, 'Friz Groundspin - Linked - Teleport next to Admiral Stonefist (APPROX 26388)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 50367 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 1, 50367, 0, 0, 9, 0, 26388, 0, 0, 0, 0, 0, '', 'Friz Groundspin: fleet flight only with Twilight Skies taken');

-- 24695 Ever Watching From Above (Un'Goro): each of Nablya's four observation levers casts a spell on the user whose
-- observation scene would credit one creature. Only the Gorilla lever had a row; the other three get theirs.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (72168, 72179, 72197);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(72168, 38358, 0, '24695 Ever Watching From Above: Bloodpetal Observation Lever pulled = bloodpetal observed'),
(72179, 38520, 0, '24695 Ever Watching From Above: Pterrordax Observation Lever pulled = pterrordax observed'),
(72197, 38521, 0, '24695 Ever Watching From Above: Diemetradon Observation Lever pulled = diemetradon observed');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- APPROX: 32192 Bloodlines (Horde, Kun-Lai, Ruins of Korune): "Free 6 Domination Mages by killing Korune Wardens". The
-- Korune Warden (67587) is spawned nowhere; the ruins next to the prisoners hold 12 Korune Guardians (67574). Each one
-- killed frees one blood elf (credit 67605).
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 32192;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(67574, 32192, 67605, 1, '32192 Bloodlines: Korune Guardian killed = one Domination Mage freed (APPROX, Korune Warden not spawned)');

-- APPROX: campaign "find X" quests whose credit is "arrived by kite" (Tak-Tak's / Fennie's Kite flight, 68719-68747, from a
-- flight script we do not have). The kite is only the ride: here, coming within 15 yd of the person you are sent to counts.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (32256, 32351, 32355, 32363, 32376);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(67840, 15, 32256, 68719, 0, 1, '32256 Rise Of An Empire: found Garrosh at the Shrine of Two Moons (APPROX, no kite)'),
(68287, 15, 32351, 68723, 0, 1, '32351 Echoes of Thunder: found Baine Bloodhoof (APPROX, no kite)'),
(68004, 15, 32355, 68747, 0, 1, '32355 The Harmonic Mallet: found Anduin at the Tomb of Conquerors (APPROX, no kite)'),
(68287, 15, 32363, 68724, 0, 1, '32363 The Kun-Lai Expedition: found Baine at Garrosh''ar Advance (APPROX, no kite)'),
(68370, 15, 32376, 68722, 0, 1, '32376 To the Valley!: found your "Friend from Silvermoon" (APPROX, no kite)');
DELETE FROM `arpg_test_spot` WHERE `name` = 'shrine-garrosh';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('shrine-garrosh', 870, 1731.0, 897.0, 487.5, 0, 'quest pass 36: next to Garrosh at the Shrine of Two Moons, 32256');

-- APPROX: Elemental Bonds (Thrall and Aggra, 85). Retail runs a scripted vision per part, driven by event controllers
-- (53655 / 53744 / 53926, spawned nowhere). Here the fight's own enemies give the credit when killed:
--   29328 Desire (Abyssal Breach, Vashj'ir): Vortex of Longing -> Thrall protected (53655), Tides of Longing -> Aggra (53670)
--   29329 Patience (Deepholm): Corestone of Patience -> Thrall broken out (53744)
--   29330 Fury (Molten Front): Flames of Fury next to Aggra's totems -> totems activated (53926)
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (29328, 29329, 29330);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(53647, 29328, 53655, 1, '29328 Elemental Bonds: Desire - Vortex of Longing killed = Thrall protected (APPROX)'),
(53646, 29328, 53670, 1, '29328 Elemental Bonds: Desire - Tides of Longing killed = Aggra protected (APPROX)'),
(53894, 29329, 53744, 1, '29329 Elemental Bonds: Patience - Corestone of Patience killed = Thrall freed (APPROX)'),
(53929, 29330, 53926, 1, '29330 Elemental Bonds: Fury - Flames of Fury killed = Aggra''s totems activated (APPROX)');
