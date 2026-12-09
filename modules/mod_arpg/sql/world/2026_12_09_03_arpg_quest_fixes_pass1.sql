-- q4-pandaria-quests, quest pass 1 (skill fix-quests, 2026-12-09): credits that had no way to arrive. Idempotent.

-- 1. 30927 Give Them Peace (Townlong Steppes): "give peace to 10 Fear-Stricken Sentinels by closing their eyes".
--    The fallen Sentinel (62276, permanent feign death) is clicked; it casts Give Peace (118952) on the clicker, which gives the
--    kill credit 62298 (effect 0, target = the clicker) and drops the Sentinel's own auras. The Sentinel then despawns
--    (respawn 5 min) so one body counts once. Only while the quest is open.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 62276;   -- UNIT_NPC_FLAG_SPELLCLICK
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 62276;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(62276, 118952, 2, 0);   -- cast_flags 2: the Sentinel casts at the clicker
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 62276;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 62276, 118952, 0, 0, 9, 0, 30927, 0, 0, 0, 0, 0, '', 'ARPG q4: Fear-Stricken Sentinel click only with 30927 Give Them Peace active');
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 62276 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 62276 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(62276, 0, 0, 0, 73, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
 'Fear-Stricken Sentinel - On Spellclick - Despawn in 2 s (30927 Give Them Peace)');

-- 2. 29733 SI:7 Report: Lost in the Woods (Jade Forest): "Listen to Rell's report" (credit 67152; the retail debriefing spell
--    132159 has no caster here). Talking to Rell Nightwind (55333, giver + ender) gives it while the quest is open.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 55333 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 55333 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(55333, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 67152, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Rell Nightwind - On Gossip Hello - Quest Credit 67152 (29733 SI:7 Report: Lost in the Woods)');

-- 3. 31077 Evie Stormstout (Dread Wastes, Sunset Brewgarden): "Meet up with Chen" (65408) and "Eulogize Evie" (62964). Retail plays
--    a scene (spell 122988 summons Evie's spirit); here talking to Chen Stormstout (67138, giver + ender) gives both credits.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 67138 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 67138 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(67138, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 65408, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Chen Stormstout - On Gossip Hello - Quest Credit 65408 Meet up with Chen (31077 Evie Stormstout)'),
(67138, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 62964, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Chen Stormstout - On Gossip Hello - Quest Credit 62964 Eulogize Evie (31077 Evie Stormstout)');

-- 4. 29951 Muddy Water (Valley of the Four Winds): the Muddy Water pools (object 209921, goober for 29951, 83 spawns) cast only a
--    dummy (106309), so the Stoppered Vial of Muddy Water (76356) never arrived. Using a pool now gives the vial (quest open only).
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 209921 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 209921 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(209921, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 56, 76356, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Muddy Water - On Use - Add Item Stoppered Vial of Muddy Water (29951 Muddy Water)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 209921 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 209921, 1, 0, 9, 0, 29951, 0, 0, 0, 0, 0, '', 'ARPG q4: Muddy Water gives the vial only with 29951 active');

-- 5. 30695 Ahead on the Way (Krasarang Wilds, Temple of the Red Crane): killing the Maw of Despair in each pagoda cleanses it.
--    East pagoda Maw 59237 -> "East Pagoda Cleansed" 59314, west pagoda Maw 59315 -> "West Pagoda Cleansed" 59313.
UPDATE `creature_template` SET `KillCredit1` = 59314 WHERE `entry` = 59237;
UPDATE `creature_template` SET `KillCredit1` = 59313 WHERE `entry` = 59315;

-- 6. 29900 An Ancient Legend (Jade Forest, Den of Sorrow): the Shade of Ling Heartfist (56441) now drops the Song of the Vale
--    (79875) for players on the quest (negative chance = quest drop).
DELETE FROM `creature_loot_template` WHERE `entry` = 56441 AND `item` = 79875;
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(56441, 79875, -100, '', 0, 1, 1);

-- 7. 29753 Back to Nature (Jade Forest, Tideview Thicket): "8 beast spirits returned to nature". Retail: smash Spirit Bottles; the
--    raging spirits must be subdued. The bottle's release script (104740, script effect) does not exist here, so subduing a Raging
--    Beast Spirit (55790, 21 spawns) gives the credit 55462.
UPDATE `creature_template` SET `KillCredit1` = 55462 WHERE `entry` = 55790;
