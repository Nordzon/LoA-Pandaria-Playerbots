-- ARPG quest fixes, pass 51 (2026-12-16, owner report). Idempotent.

-- 25707 The Future of the Rockpool (Blasted Lands, Bloodwash Cavern): "Drag the Abandoned Bloodwash Crate to the Forbidding
--    Sea". Retail puts the player in a vehicle; here nothing was scripted (clicking the crate did nothing). APPROX (owner:
--    "the crate follows me with a leash of some sort and can be finished in the nearby sea; nothing with the crates before
--    picking up or after turning in"):
--    - Abandoned Bloodwash Crate (41402, giver + hand-in): its menu 11507 shows only "<Continue helping the Rockpool
--      tadpoles.>", and only while 25707 is in progress and no dragged crate is near (no second crate). Options 0 / 1 hidden.
--    - Picking it summons a dragged crate (41454, 10 min) that follows the player 2 yd behind.
--    - When the dragged crate is in The Forbidding Sea (area 5096) the player gets the credit (41402) and it sinks (despawns).
--    The lone 41454 spawn in the sea (guid 313939, -12626.4 -3731.8 -1.4, 300 s; no function) is removed so the new script
--    has only summoned crates.
DELETE FROM `creature` WHERE `guid` = 313939 AND `id` = 41454;

UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` IN (41402, 41454);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (41402, 41454) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41402, 0, 0, 1, 62, 0, 100, 0, 11507, 2, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - On Gossip Option 2 Selected - Store invoker (ARPG pass 51)'),
(41402, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 12, 41454, 3, 600000, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - Linked - Summon dragged crate at the player, 10 min (ARPG pass 51)'),
(41402, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - Linked - Close gossip (ARPG pass 51)'),
(41402, 0, 3, 0, 17, 0, 100, 0, 41454, 0, 0, 0, 100, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'Abandoned Bloodwash Crate - On Summoned Dragged Crate - Send it the player (ARPG pass 51)'),
(41454, 0, 0, 0, 1, 0, 100, 0, 500, 500, 0, 0, 29, 2, 3, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0,
  'Dragged Bloodwash Crate - OOC once - Follow the player 2 yd behind (angle 3 rad) (ARPG pass 51)'),
(41454, 0, 1, 2, 1, 0, 100, 0, 2000, 2000, 1000, 1000, 33, 41402, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0,
  'Dragged Bloodwash Crate - OOC every 1 s, in The Forbidding Sea - Tadpoles returned credit to the player (ARPG pass 51)'),
(41454, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
  'Dragged Bloodwash Crate - Linked - Despawn in 2 s (ARPG pass 51)');

-- Event 1 of 41454 runs only in area 5096 (condition on the crate itself, ConditionTarget 1).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 41454;
-- Menu 11507: options 0 / 1 never (taken AND rewarded cannot both hold), option 2 while 25707 is in progress, no 41454 near.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 11507;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
  `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`,
  `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 2, 41454, 0, 0, 23, 1, 5096, 0, 0, 0, 0, 0, '', 'Dragged Bloodwash Crate: credit only in The Forbidding Sea (ARPG pass 51)'),
(15, 11507, 0, 0, 0, 9, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate option 0 hidden (ARPG pass 51)'),
(15, 11507, 0, 0, 0, 8, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate option 0 hidden (ARPG pass 51)'),
(15, 11507, 1, 0, 0, 9, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate option 1 hidden (ARPG pass 51)'),
(15, 11507, 1, 0, 0, 8, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate option 1 hidden (ARPG pass 51)'),
(15, 11507, 2, 0, 0, 9, 0, 25707, 0, 0, 0, 0, 0, '', 'Rockpool crate: drag option while 25707 is in progress (ARPG pass 51)'),
(15, 11507, 2, 0, 0, 29, 0, 41454, 40, 0, 1, 0, 0, '', 'Rockpool crate: drag option only without a dragged crate near (ARPG pass 51)');
