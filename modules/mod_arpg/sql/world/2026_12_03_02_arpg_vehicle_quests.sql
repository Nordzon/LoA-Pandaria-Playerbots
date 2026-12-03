-- Owner 2026-12-03: "check for other quests with similar issues [as 26058 Krom'gar guns] ... where we need to mount static
-- defense-like structures". Survey (change q3-vehicle-quests): client spells that summon a player-driven vehicle
-- (SummonProperties control 4) or hold CONTROL_VEHICLE, which nothing on our server ever casts (no spellclick, SmartAI,
-- spell link, trigger, quest source spell or C++). Two quests on the owner's path had no way to get the vehicle at all.
-- Neither TCPP nor upstream scripts them. Playbook: docs/QUEST-FIX-PLAYBOOK.md. Idempotent.

-- =====================================================================================================================
-- 26082 To Battlescar! (Stonetalon, Horde, General Grebo 42050): "Use the Krom'gar Demolisher to destroy 5 Darnassian
-- Glaive Throwers and any 20 Alliance soldiers". 78374 "Summon Krom'gar Demolisher" summons 42055 as a vehicle
-- (SummonProperties 161 = vehicle: the caster is seated and the vehicle takes the caster's faction). Nothing cast it.
-- Seat 7964 can control (player drives). Its action bar was empty: 78371 Hurl Boulder (missile, 78370 area damage),
-- 78372 Ram (spells right after the summon spell). Kills by the vehicle credit its driver; soldiers count through
-- KillCredit2 42056. No phasing involved.
-- Accepting the quest seats you; Grebo's gossip gives another Demolisher while the quest is in the log.
UPDATE `creature_template` SET `spell1` = 78371, `spell2` = 78372, `minlevel` = 30, `maxlevel` = 30, `Health_mod` = 10,
    `AIName` = 'SmartAI' WHERE `entry` = 42055;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910260 WHERE `entry` = 42050;

DELETE FROM `npc_text` WHERE `ID` = 910260;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910260, 'The Demolishers are fueled and loaded. Battlescar Valley is to the south - flatten everything that wears blue.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910260;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910260, 910260, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910260;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`,
    `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910260, 0, 0, 'I need a Krom''gar Demolisher.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910260;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 910260, 0, 0, 0, 9, 0, 26082, 0, 0, 0, 0, 0, '', 'mod_arpg: Grebo Demolisher option needs 26082 in the log');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 42050 AND `source_type` = 0 AND `id` BETWEEN 10 AND 13;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(42050, 0, 10, 0, 19, 0, 100, 0, 26082, 0, 0, 0, 0, 85, 78374, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: General Grebo - On quest 26082 accepted - player summons and rides a Krom''gar Demolisher'),
(42050, 0, 11, 12, 62, 0, 100, 0, 910260, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: General Grebo - On gossip option 0 - close gossip'),
(42050, 0, 12, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 78374, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: General Grebo - Linked - player summons and rides a Krom''gar Demolisher');

-- The Demolisher goes away when you step out (else every re-summon leaves one standing around).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 42055 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(42055, 0, 0, 0, 28, 0, 100, 0, 0, 0, 0, 0, 0, 41, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Krom''gar Demolisher - On passenger removed - despawn');

-- =====================================================================================================================
-- 26649 Drive-By Piracy (Cape of Stranglethorn, Ironpatch 2547): "Speak with the Bloodsail Oarsman outside the Crimson
-- Veil, then use the cannon to kill 75 Venture Co. Oil Workers". The Oarsman (43605) had a gossip menu (11748) with no
-- option. 81537 "Bloodsail Attack Boat" summons 43588 as a vehicle at a database position (target 17), and there was no
-- spell_target_position row either. Seat 8240 can control (player steers). Action bar: 81541 "Fire!" (missile, 81540 area
-- damage + knockback). Oil Workers (43596, faction 14) count directly. No phasing involved.
UPDATE `creature_template` SET `spell1` = 81541, `minlevel` = 33, `maxlevel` = 33, `Health_mod` = 10,
    `AIName` = 'SmartAI' WHERE `entry` = 43588;

DELETE FROM `spell_target_position` WHERE `id` = 81537;
INSERT INTO `spell_target_position` (`id`, `effIndex`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`,
    `target_orientation`) VALUES
(81537, 0, 0, -14876, 295.939, 0.6, 2.44346);   -- the Oarsman's own spot (he waits in the water by the Crimson Veil)

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 11748 AND `OptionID` = 0;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`,
    `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(11748, 0, 0, 'Ironpatch sent me. I need a boat with a cannon.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 11748 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 11748, 0, 0, 0, 9, 0, 26649, 0, 0, 0, 0, 0, '', 'mod_arpg: Bloodsail Oarsman boat option needs 26649 in the log');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 43605 AND `source_type` = 0 AND `id` BETWEEN 10 AND 11;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(43605, 0, 10, 11, 62, 0, 100, 0, 11748, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Bloodsail Oarsman - On gossip option 0 - close gossip'),
(43605, 0, 11, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 81537, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Bloodsail Oarsman - Linked - player summons and steers a Bloodsail Attack Boat');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 43588 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(43588, 0, 0, 0, 28, 0, 100, 0, 0, 0, 0, 0, 0, 41, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Bloodsail Attack Boat - On passenger removed - despawn');

-- =====================================================================================================================
-- 26697 The Final Voyage of the Brashtide (Cape of Stranglethorn, Baron Revilgaz 2496): "Speak with Kebok in Booty Bay to
-- board a Bold Wind Rider. Then use the handbombs to kill 85 Brashtide Crewmen and destroy 6 Attack Boats".
-- What was missing:
--  * Kebok (737) only had "I need another wind rider", which teleports you onto the Riptide (upstream's stopgap for 26703
--    Bloodsail's End, which works: aggroing Firallon gives its credit). Nothing cast 81883 "Summon Wind Rider" (43777,
--    vehicle summon at a database spot - no spell_target_position row either). Seat 8272 can control: the player flies it.
--  * Its action bar was empty: 81886 Throw Handbombs (missile -> 81885 Explosives Impact: two dummy effects and a knockback
--    on "units of an entry" in the area, which need implicit-target conditions to pick anyone).
--  * The dummies need a script: here SmartAI on the targets - hit by 81885 = kill credit to the bomber's rider + die.
--  * The fleet (43790 boats with 43717 crews) sat in phase mask 2, which nothing gives a player (81890 "Force AoBB Phase"
--    is phase id 239 and nothing casts it either): moved to mask 3 so they are always there, like any other enemy camp.
UPDATE `creature_template` SET `spell1` = 81886, `minlevel` = 33, `maxlevel` = 33, `Health_mod` = 10,
    `AIName` = 'SmartAI' WHERE `entry` = 43777;
DELETE FROM `creature_template_movement` WHERE `CreatureId` = 43777;
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`) VALUES (43777, 1, 0, 1, 0);

DELETE FROM `spell_target_position` WHERE `id` = 81883;
INSERT INTO `spell_target_position` (`id`, `effIndex`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`,
    `target_orientation`) VALUES
(81883, 0, 0, -14445.0, 514.5, 27.0, 6.17846);   -- next to Kebok on the Booty Bay flight platform

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 12643 AND `OptionID` = 1;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`,
    `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(12643, 1, 0, 'I need a wind rider and a sack of handbombs for the Brashtide fleet.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12643 AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(15, 12643, 1, 0, 0, 9, 0, 26697, 0, 0, 0, 0, 0, '', 'mod_arpg: Kebok wind rider option needs 26697 in the log');

-- Kebok's rows 0-1 (option 0 -> teleport + close) stay; option 1 gets its own pair.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 737 AND `source_type` = 0 AND `id` BETWEEN 10 AND 11;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(737, 0, 10, 11, 62, 0, 100, 0, 12643, 1, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Kebok - On gossip option 1 - close gossip'),
(737, 0, 11, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 81883, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Kebok - Linked - player summons and flies a Bold Wind Rider (26697)');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 43777 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(43777, 0, 0, 0, 28, 0, 100, 0, 0, 0, 0, 0, 0, 41, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Bold Wind Rider - On passenger removed - despawn');

-- Explosives Impact (81885, all three effects) picks Brashtide Crewmen and Attack Boats in the blast.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 81885;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(13, 7, 81885, 0, 0, 31, 0, 3, 43717, 0, 0, 0, 0, '', 'mod_arpg: Explosives Impact hits Brashtide Crewmen'),
(13, 7, 81885, 0, 1, 31, 0, 3, 43790, 0, 0, 0, 0, '', 'mod_arpg: Explosives Impact hits Brashtide Attack Boats');

-- Hit by a handbomb: credit the rider(s) of the bombing wind rider (the invoker is the vehicle; SMART_ACTION_CALL_KILLEDMONSTER
-- credits a vehicle's passengers), then die. Respawn stays 60 s, so the 85 crewmen keep coming.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (43717, 43790);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (43717, 43790) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
    `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(43717, 0, 0, 1, 8, 0, 100, 0, 81885, 0, 0, 0, 0, 33, 43717, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Brashtide Crewman - On handbomb hit - kill credit to the bomber (26697)'),
(43717, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Brashtide Crewman - Linked - die'),
(43790, 0, 0, 1, 8, 0, 100, 0, 81885, 0, 0, 0, 0, 33, 43790, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Brashtide Attack Boat - On handbomb hit - kill credit to the bomber (26697)'),
(43790, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    'mod_arpg: Brashtide Attack Boat - Linked - sink');

UPDATE `creature` SET `phaseMask` = 3 WHERE `id` IN (43717, 43790) AND `map` = 0;
