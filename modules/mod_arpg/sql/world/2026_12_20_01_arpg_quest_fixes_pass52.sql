-- ARPG quest fixes, pass 52 (2026-12-20, owner report). Idempotent.

-- 25707 The Future of the Rockpool (Blasted Lands): after pass 51 the owner still got nothing on clicking an Abandoned
--    Bloodwash Crate (no menu, no dragged crate). The crate (41402) is a vehicle (VehicleId 820; retail drags it from a
--    vehicle seat), and the pass 51 route needed its gossip menu. Pass 52 adds the click route retail uses: SPELLCLICK npcflag
--    + a click spell, offered only while 25707 is in progress and no dragged crate is near (the core hides the click flag from
--    anyone else, so the hand-in / quest window works as before). The click runs the same chain as the menu option: store the
--    player, summon the dragged crate (41454), which follows him and gives the credit in The Forbidding Sea (pass 51 rows).
--    Click spell 77523 "Bloodwash Crate Visual" (dummy aura the crate already wears): cast_flags 0 = the crate casts it on itself,
--    which changes nothing.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 41402;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 41402;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (41402, 77523, 0, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 41402;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
  `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`,
  `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 41402, 77523, 0, 0, 9, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate click: 25707 in progress (ARPG pass 52)'),
(18, 41402, 77523, 0, 0, 29, 1, 41454, 40, 0, 1, 0, 0, '', 'Rockpool crate click: no dragged crate near (ARPG pass 52)');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 41402 AND `source_type` = 0 AND `id` IN (4, 5);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41402, 0, 4, 5, 73, 0, 100, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - On Spellclick - Store clicker (ARPG pass 52)'),
(41402, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 12, 41454, 3, 600000, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - Linked - Summon dragged crate at the clicker, 10 min (ARPG pass 52)');

-- Test spot for GM 84: 2 yd from Abandoned Bloodwash Crate guid 163505.
DELETE FROM `arpg_test_spot` WHERE `name` = 'rockpool-crate';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('rockpool-crate', 0, -12120.0, -3413.4, 33.5, 0.0, 'quest pass 52: 2 yd from Abandoned Bloodwash Crate 163505, 25707');

-- Gossip options that could never show: the core lists an option only if its OptionNpcflag shares a bit with the NPC's
-- npcflag, and these four SmartAI quest menus had 0 (found by GM 84's new gossip check on the Rockpool crate: "options=-").
-- 11507 Rockpool crate (25707), 12042 Siege Tank Commander, 12055 Thordun Hammerblow (27516), 12238 Slacking Laborer (27969,
-- quest pass 8): each has a SmartAI gossip-select script. 1 = UNIT_NPC_FLAG_GOSSIP.
UPDATE `gossip_menu_option` SET `OptionNpcflag` = 1 WHERE `OptionNpcflag` = 0 AND `MenuID` IN (11507, 12042, 12055, 12238);