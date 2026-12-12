-- Quest pass 28 (owner 2026-12-12, Badlands): The Warden's Game (27885) and The Sentinel's Game (27886).
-- Both are statue puzzles at the Stone Slab / Marble Slab (Badlands, Uldaman approach): the pawns (46344, 46395, 46397),
-- the controllers (46339, 46396) and their click spells are not in our DB, nor in TCPP's, so the puzzles cannot be played.
-- Approximation (tier 3): using the slab again after accepting counts the game as solved (credit 46339 / 46398), and the
-- same click opens the hand-in. The real puzzles are in docs/QUEST-BACKLOG.md. Idempotent.

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (206335, 206336) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (206335, 206336) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(206335, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 46339, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Stone Slab - On Use - Quest Credit Warden''s Game Completed (27885 The Warden''s Game, puzzle not scripted)'),
(206336, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 46398, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Marble Slab - On Use - Quest Credit Sentinel''s Game Completed (27886 The Sentinel''s Game, puzzle not scripted)');
