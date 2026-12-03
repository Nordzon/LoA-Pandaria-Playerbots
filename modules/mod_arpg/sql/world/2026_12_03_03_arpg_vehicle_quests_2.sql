-- q3-vehicle-quests, second sweep (owner 2026-12-03: "look at them" - the Alliance-only and 80+ vehicle quests too).
-- A vehicle with an enterable seat always shows the click cursor (Vehicle.cpp sets SPELLCLICK), but without an
-- npc_spellclick_spells row Unit::HandleSpellClick does nothing - the Krom'gar gun symptom. Two kinds of fix here:
--  1. click data the Cataclysm Preservation Project (TCPP) has and we lack, for open-world vehicles we spawn, where TCPP lets
--     the player click (npcflag SPELLCLICK) or gates the click on a quest. Left out: Twilight Highlands Horde-intro zeppelins
--     and formation bunnies (need the whole event script), dungeon/raid NPCs, Gilneas and Dragon Soul (our C++ handles them).
--  2. ride quests whose ride nobody hands out: a gossip option on the quest NPC gives the ride credit; gen_quest_rides.py
--     then adds the flight path / teleport (same as the 2026-11-29 rides). Idempotent.
-- npc_spellclick_spells (+ their click conditions) ported from TCPP for open-world vehicles we spawn but nobody could board.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (25334, 26048, 27213, 29857, 30134, 36972, 39140, 45005, 52809, 52812, 53561);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(25334, 46598, 1, 0),
(26048, 46407, 0, 0),
(27213, 43671, 0, 0),
(29857, 55460, 3, 0),
(30134, 43671, 1, 1),
(30134, 56603, 1, 0),
(36972, 46598, 0, 0),
(39140, 73518, 1, 0),
(45005, 84071, 1, 0),
(52809, 46598, 0, 0),
(52812, 46598, 0, 0),
(53561, 99471, 1, 0),
(53561, 99473, 2, 0);
--   (25334, 46598, 1, 0)   -- Horde Siege Tank
--   (26048, 46407, 0, 0)   -- Storm Totem
--   (27213, 43671, 0, 0)   -- Onslaught Warhorse
--   (29857, 55460, 3, 0)   -- Frostbite
--   (30134, 43671, 1, 1)   -- Brann's Flying Machine
--   (30134, 56603, 1, 0)   -- Brann's Flying Machine
--   (36972, 46598, 0, 0)   -- Grit
--   (39140, 73518, 1, 0)   -- Aronus
--   (45005, 84071, 1, 0)   -- Wyvern
--   (52809, 46598, 0, 0)   -- Blax Bottlerocket
--   (52812, 46598, 0, 0)   -- Toy Cart
--   (53561, 99471, 1, 0)   -- Stonebull Crayfish
--   (53561, 99473, 2, 0)   -- Stonebull Crayfish
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (25334, 26048, 27213, 29857, 30134, 36972, 39140, 45005, 52809, 52812, 53561);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 25334, 46598, 0, 0, 9, 0, 11652, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Player must have The Plains of Nasam taken but not completed to use Horde Siege tank'),
(18, 26048, 46407, 0, 0, 9, 0, 11895, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Required quest active for spellclick'),
(18, 27213, 43671, 0, 0, 31, 0, 3, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Only npcs can use Onslaught Warhorse spellclick'),
(18, 29857, 55460, 0, 0, 9, 0, 12910, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Ride Frostbite (Khaliisi''s Pet) Spellclick requires Active (taken) quest ''Sniffing Out the Perpetrator''.'),
(18, 30134, 43671, 0, 0, 31, 0, 3, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Only npc for spellclick'),
(18, 30134, 56603, 0, 0, 9, 0, 12973, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Required quest active for spellclick'),
(18, 39140, 73518, 0, 0, 28, 0, 25316, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Required quest complete for spellclick'),
(18, 45005, 84071, 0, 0, 28, 0, 27123, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Required quest active for spellclick'),
(18, 53561, 99471, 0, 0, 8, 0, 29349, 0, 0, 1, 0, 0, '', 'mod_arpg (from TCPP): Quest can''t be rewarded for spellclick'),
(18, 53561, 99471, 0, 0, 9, 0, 29349, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Quest must be active for spellclick'),
(18, 53561, 99473, 0, 0, 8, 0, 29349, 0, 0, 1, 0, 0, '', 'mod_arpg (from TCPP): Quest can''t be rewarded for spellclick'),
(18, 53561, 99473, 0, 0, 9, 0, 29349, 0, 0, 0, 0, 0, '', 'mod_arpg (from TCPP): Quest must be active for spellclick');

-- ---------------------------------------------------------------------------------------------------------------------
-- Ride quests. 26074 Beginning of the End (Overlord Krom'gar -> Jibbly, Sludgewerks) and 26077 Final Delivery (Jibbly ->
-- General Grebo, Cliffwalker Post): balloon rides (78347 / 78352 summon a personal balloon on a path) - nothing casts them
-- and the parked balloons have no click. 25120 Marley's Final Flight (Southern Barrens, Alliance): Marley's flying machine
-- spin, no script. 25652 Commandeer That Balloon! (Stonetalon, Alliance): Boog's menu has no option.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910261 WHERE `entry` = 42033;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910262 WHERE `entry` = 39155;
DELETE FROM `npc_text` WHERE `ID` IN (910261, 910262);
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910261, 'Balloon''s inflated, sandbags are off. Mind the gas leak.', '', 0, 0, 1),
(910262, 'She''s fueled, she''s loud and she mostly stays in the air. Hop in!', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (910261, 910262);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910261, 910261, 0), (910262, 910262, 0);
DELETE FROM `gossip_menu_option` WHERE (`MenuID` IN (11565, 11449) AND `OptionID` = 10) OR `MenuID` IN (910261, 910262);
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(11565, 10, 0, 'I''m ready. Send me to the Sludgewerks in the balloon.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(910261, 0, 0, 'Take me to Cliffwalker Post in the balloon.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(910262, 0, 0, 'Let''s take her for a spin, Marley.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0),
(11449, 10, 0, 'I''ll ride the balloon and stop it.', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND ((`SourceGroup` IN (11565, 11449) AND `SourceEntry` = 10) OR `SourceGroup` IN (910261, 910262));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 11565, 10, 0, 0, 9, 0, 26074, 0, 0, 0, 0, 0, '', 'mod_arpg: balloon ride needs 26074 in the log'),
(15, 910261, 0, 0, 0, 9, 0, 26077, 0, 0, 0, 0, 0, '', 'mod_arpg: balloon ride needs 26077 in the log'),
(15, 910262, 0, 0, 0, 9, 0, 25120, 0, 0, 0, 0, 0, '', 'mod_arpg: flying machine spin needs 25120 in the log'),
(15, 11449, 10, 0, 0, 9, 0, 25652, 0, 0, 0, 0, 0, '', 'mod_arpg: balloon ride needs 25652 in the log');
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (41023, 42033, 39155, 40879) AND `AIName` = '' AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (41023, 42033, 39155, 40879) AND `source_type` = 0 AND `id` BETWEEN 20 AND 21;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41023, 0, 20, 21, 62, 0, 100, 0, 11565, 10, 0, 0, 0, 33, 42030, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Overlord Krom''gar - option - balloon ride credit (26074)'),
(41023, 0, 21, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Overlord Krom''gar - balloon linked - close gossip'),
(42033, 0, 20, 21, 62, 0, 100, 0, 910261, 0, 0, 0, 0, 33, 42037, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Jibbly Rakit - option - balloon ride credit (26077)'),
(42033, 0, 21, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Jibbly Rakit - balloon linked - close gossip'),
(39155, 0, 20, 21, 62, 0, 100, 0, 910262, 0, 0, 0, 0, 33, 39187, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Marley Twinbraid - option - final flight credit (25120)'),
(39155, 0, 21, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Marley Twinbraid - spin linked - close gossip'),
(40879, 0, 20, 21, 62, 0, 100, 0, 11449, 10, 0, 0, 0, 33, 41009, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Boog - option - balloon credit (25652)'),
(40879, 0, 21, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'mod_arpg: Boog - balloon linked - close gossip');

-- ---------------------------------------------------------------------------------------------------------------------
-- More TCPP click rows: player turrets / mounts whose seat is enterable but had no click (TCPP flags copied as they are).
-- 43259 Rocket Defense Turret (New Tinkertown), 46208 Clean Cannon X-2 (Dun Morogh), 47210 / 42314 Air Defense Cannon,
-- 49848 Krazz Cannon, 49135 Skyshredder Turret (28591 Off The Wall), 31432 Ghostwing, 31050 Safirdrang (Icecrown).
-- Not ported: TCPP rows that seat NPCs (Twilight Abductors, gryphons, bunnies) - they would let players hop on enemies.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (43259, 46208, 47210, 42314, 49848, 49135, 31432, 31050);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(43259, 46598, 0, 0), (46208, 46598, 0, 0), (47210, 46598, 1, 0), (42314, 46598, 0, 0),
(49848, 46598, 1, 0), (49135, 57346, 1, 0), (31432, 59091, 1, 0), (31050, 46598, 1, 0);

-- ---------------------------------------------------------------------------------------------------------------------
-- 24939 Run Out the Guns (Southern Barrens, Alliance, Cannoneer Smythe): "Use a Northwatch Shore Battery to destroy 10
-- Rageroar Rowboats". The 4 batteries (38754) had no click and no action bar. Its own spell 72741 "Fire the Battery" ends
-- in a dummy on the ground (72755) that touches no unit, and the rowboats (38747) are unselectable, so ordinary enemy
-- damage skips them. Use 81541 "Fire!" (the Drive-By Piracy boat cannon): its blast 81540 hits units by ENTRY, which needs
-- no hostility; kills credit the gunner (loot recipient = charmer). Its targets are listed below for both quests.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 38754;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (38754, 46598, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 38754;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(18, 38754, 46598, 0, 0, 9, 0, 24939, 0, 0, 0, 0, 0, '', 'mod_arpg: Northwatch Shore Battery needs 24939 in the log');
UPDATE `creature_template` SET `spell1` = 81541 WHERE `entry` = 38754;

-- "Fire!" blast (81540, effects 0 damage + 1 knockback): without target conditions an ENTRY area picks every unit in it.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 81540;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(13, 3, 81540, 0, 0, 31, 0, 3, 43596, 0, 0, 0, 0, '', 'mod_arpg: Fire! hits Venture Co. Oil Workers (26649)'),
(13, 3, 81540, 0, 1, 31, 0, 3, 38747, 0, 0, 0, 0, '', 'mod_arpg: Fire! hits Rageroar Rowboats (24939)');

-- ---------------------------------------------------------------------------------------------------------------------
-- 26708 AHHHHHHHHHHHH! AHHHHHHHHH!!! (Redridge, Alliance, Colonel Troteman): "Use the Bravo Company Siege Tank to kill 200
-- Blackrock soldiers". The parked tank (43734, next to Troteman) had no click, no action bar and faction 35 (friendly to
-- all: its guns would hit nothing). Now: click while 26708 is in the log, Stormwind faction 12 (hostile to the Blackrock
-- 1801), 81874 Machine Gun (periodic cone 81870) and 81888 Ram. Blackrock Invaders (43775; Drake Riders credit as them)
-- respawn in 20 s instead of minutes: 14 spawns for 200 kills.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 43734;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (43734, 46598, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 43734;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(18, 43734, 46598, 0, 0, 9, 0, 26708, 0, 0, 0, 0, 0, '', 'mod_arpg: Bravo Company Siege Tank needs 26708 in the log');
UPDATE `creature_template` SET `faction` = 12, `spell1` = 81874, `spell2` = 81888 WHERE `entry` = 43734;
UPDATE `creature` SET `spawntimesecs` = 20 WHERE `id` IN (43775, 43787) AND `map` = 0;
