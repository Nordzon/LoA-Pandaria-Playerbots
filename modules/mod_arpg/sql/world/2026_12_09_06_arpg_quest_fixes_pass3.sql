-- q4-pandaria-quests pass 3 (fix-quests skill, 2026-12-09). Idempotent.

-- 1. The Challenger's Ring (Townlong Steppes, Shado-Pan Garrison, quests from Master Snowdrift): challenge and defeat four
--    Shado-Pan masters. Retail: a gossip casts "Summon <name> for Ring Transition" (challenge credit + a fighting copy). Here the
--    fighting version that already stands in the garrison (one spawn each) takes the challenge itself:
--    gossip "I challenge you!" (quest in the log) -> challenge credit, remembers the player, turns hostile and attacks;
--    it cannot drop below 10% health; at 15% it yields -> defeat credit to the challenger, friendly again, resets.

-- Chao the Voice (63124), quest 31127
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910264 WHERE `entry` = 63124;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 63124 AND `ScriptName` = '';
DELETE FROM `npc_text` WHERE `ID` = 910264;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910264, 'The ring is open to any who would test themselves against a master of the Shado-Pan.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910264;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910264, 910264, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910264;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910264, 0, 0, 'I challenge you!', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910264;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 910264, 0, 0, 0, 9, 0, 31127, 0, 0, 0, 0, 0, '', 'ARPG q4: challenge Chao the Voice only with quest 31127 in the log');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 63124 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(63124, 0, 0, 1, 62, 0, 100, 0, 910264, 0, 0, 0, 0, 33, 63126, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - On challenge - Quest Credit 63126 (31127)'),
(63124, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Store challenger'),
(63124, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Close Gossip'),
(63124, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Turn hostile'),
(63124, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Attack the challenger'),
(63124, 0, 5, 6, 2, 0, 100, 0, 0, 15, 0, 0, 0, 33, 63127, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - At 15% health - Quest Credit 63127 to the challenger (31127)'),
(63124, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Default faction'),
(63124, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - Linked - Yield (evade)'),
(63124, 0, 8, 0, 37, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - On AI init - Cannot drop below 10% health'),
(63124, 0, 9, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chao the Voice - On reset - Cannot drop below 10% health');

-- Lao-Chin the Iron Belly (63134), quest 31128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910265 WHERE `entry` = 63134;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 63134 AND `ScriptName` = '';
DELETE FROM `npc_text` WHERE `ID` = 910265;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910265, 'The ring is open to any who would test themselves against a master of the Shado-Pan.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910265;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910265, 910265, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910265;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910265, 0, 0, 'I challenge you!', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910265;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 910265, 0, 0, 0, 9, 0, 31128, 0, 0, 0, 0, 0, '', 'ARPG q4: challenge Lao-Chin the Iron Belly only with quest 31128 in the log');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 63134 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(63134, 0, 0, 1, 62, 0, 100, 0, 910265, 0, 0, 0, 0, 33, 63133, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - On challenge - Quest Credit 63133 (31128)'),
(63134, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Store challenger'),
(63134, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Close Gossip'),
(63134, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Turn hostile'),
(63134, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Attack the challenger'),
(63134, 0, 5, 6, 2, 0, 100, 0, 0, 15, 0, 0, 0, 33, 63132, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - At 15% health - Quest Credit 63132 to the challenger (31128)'),
(63134, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Default faction'),
(63134, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - Linked - Yield (evade)'),
(63134, 0, 8, 0, 37, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - On AI init - Cannot drop below 10% health'),
(63134, 0, 9, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lao-Chin the Iron Belly - On reset - Cannot drop below 10% health');

-- Hawkmaster Nurong (64466), quest 31220
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910266 WHERE `entry` = 64466;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 64466 AND `ScriptName` = '';
DELETE FROM `npc_text` WHERE `ID` = 910266;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910266, 'The ring is open to any who would test themselves against a master of the Shado-Pan.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910266;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910266, 910266, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910266;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910266, 0, 0, 'I challenge you!', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910266;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 910266, 0, 0, 0, 9, 0, 31220, 0, 0, 0, 0, 0, '', 'ARPG q4: challenge Hawkmaster Nurong only with quest 31220 in the log');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 64466 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(64466, 0, 0, 1, 62, 0, 100, 0, 910266, 0, 0, 0, 0, 33, 64462, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - On challenge - Quest Credit 64462 (31220)'),
(64466, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Store challenger'),
(64466, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Close Gossip'),
(64466, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Turn hostile'),
(64466, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Attack the challenger'),
(64466, 0, 5, 6, 2, 0, 100, 0, 0, 15, 0, 0, 0, 33, 64463, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - At 15% health - Quest Credit 64463 to the challenger (31220)'),
(64466, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Default faction'),
(64466, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - Linked - Yield (evade)'),
(64466, 0, 8, 0, 37, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - On AI init - Cannot drop below 10% health'),
(64466, 0, 9, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hawkmaster Nurong - On reset - Cannot drop below 10% health');

-- Tenwu of the Red Smoke (64472), quest 31221
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `gossip_menu_id` = 910267 WHERE `entry` = 64472;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 64472 AND `ScriptName` = '';
DELETE FROM `npc_text` WHERE `ID` = 910267;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(910267, 'The ring is open to any who would test themselves against a master of the Shado-Pan.', '', 0, 0, 1);
DELETE FROM `gossip_menu` WHERE `MenuID` = 910267;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (910267, 910267, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 910267;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`) VALUES
(910267, 0, 0, 'I challenge you!', 0, 1, 1, 0, 0, 0, 0, NULL, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 910267;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 910267, 0, 0, 0, 9, 0, 31221, 0, 0, 0, 0, 0, '', 'ARPG q4: challenge Tenwu of the Red Smoke only with quest 31221 in the log');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 64472 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(64472, 0, 0, 1, 62, 0, 100, 0, 910267, 0, 0, 0, 0, 33, 64495, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - On challenge - Quest Credit 64495 (31221)'),
(64472, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Store challenger'),
(64472, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Close Gossip'),
(64472, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Turn hostile'),
(64472, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Attack the challenger'),
(64472, 0, 5, 6, 2, 0, 100, 0, 0, 15, 0, 0, 0, 33, 64496, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - At 15% health - Quest Credit 64496 to the challenger (31221)'),
(64472, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Default faction'),
(64472, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - Linked - Yield (evade)'),
(64472, 0, 8, 0, 37, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - On AI init - Cannot drop below 10% health'),
(64472, 0, 9, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tenwu of the Red Smoke - On reset - Cannot drop below 10% health');

-- 2. "Not offered" quests that Wowhead shows as live with a giver we have (wowhead_quests.py):
--    32722 / 32724 Forge Ahead! (Isle of Thunder daily, Alliance / Horde): hand-in was linked, the giver was not.
DELETE FROM `creature_queststarter` WHERE `quest` IN (32722, 32724);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(67985, 32722),   -- Scout Captain Elsia
(67998, 32724);   -- Scout Captain Daelin
