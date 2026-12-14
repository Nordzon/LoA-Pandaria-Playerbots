-- Quest pass 31 (owner 2026-12-14, Searing Gorge): 27959 Lunk's Adventure: Spider Rider - "Weaken 7 Glassweb Spiders so
-- Lunk can ride them" (credit 47279). Glassweb Spider (5856) at 50% health turned immune + evaded for EVERYONE (quest or
-- not: unkillable spiders), and Lunk never rode: the quest follower Lunk (47281, spell_area 88166) is a personal summon,
-- and the core's nearest-creature search skips private creatures, so the spider's script never finds him.
-- New, keyed on the player instead of Lunk: a hit from a player with the quest open puts the spider in phase 1 and stops it
-- from dying below 10%; at 50% (phase 1 only) it turns friendly + immune, players within 40 yd get the credit, it despawns.
-- Players without the quest: the spider fights to the death. A reset (evade, leash) clears the 10% floor (owner 2026-12-14:
-- spiders hit during the quest stayed unkillable at 10% after an evade had dropped their phase). APPROX: no ride, Lunk stays silent; a spider killed by a
-- player with the quest (pet / DoT kill races) still counts. Test spot 'searing-spiders' for GM test 84. Idempotent.
DELETE FROM `arpg_test_spot` WHERE `name` = 'searing-spiders';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('searing-spiders', 0, -6713.75, -1811.65, 252.29, 0, 'pass 31: Searing Gorge Glassweb Spiders (27959 Lunk)');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 5856 AND `source_type` = 0 AND `id` IN (1, 2, 3, 4, 5, 9, 10, 11, 12);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(5856, 0, 1, 10, 32, 0, 100, 1, 1, 2000000000, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Damaged by a player on 27959 - Invincible below 10% (ARPG pass 31)'),
(5856, 0, 10, 0, 61, 0, 100, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Linked - Set Phase 1 (ARPG pass 31)'),
(5856, 0, 2, 3, 2, 1, 100, 1, 0, 50, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - On 0-50% HP in phase 1 - Set Home (ARPG pass 31)'),
(5856, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Linked - Set Faction Friendly (ARPG pass 31)'),
(5856, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Linked - Set Immune Flags'),
(5856, 0, 5, 11, 61, 0, 100, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Linked - Evade'),
(5856, 0, 11, 0, 61, 0, 100, 0, 0, 0, 0, 0, 80, 5856000, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Linked - Run ride script (ARPG pass 31)'),
(5856, 0, 9, 0, 6, 0, 100, 0, 0, 0, 0, 0, 33, 47279, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - On Death by a player on 27959 - Spider Rider credit (ARPG pass 31 APPROX)'),
(5856, 0, 12, 0, 25, 0, 100, 0, 0, 0, 0, 0, 42, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - On Reset - Killable again (ARPG pass 31: an evade drops phase 1, so the 10% floor must go too)');

-- Gates: the hit / the killing blow must come from a player with 27959 open (ConditionTarget 0 = invoker).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 5856 AND `SourceId` = 0 AND `SourceGroup` IN (2, 3, 10, 11);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 2, 5856, 0, 0, 9, 0, 27959, 0, 0, 0, 0, 0, '', 'ARPG pass 31: Glassweb Spider hit by a player on Spider Rider'),
(22, 10, 5856, 0, 0, 9, 0, 27959, 0, 0, 0, 0, 0, '', 'ARPG pass 31: Glassweb Spider killed by a player on Spider Rider');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 5856000 AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(5856000, 9, 0, 0, 0, 0, 100, 0, 1500, 1500, 0, 0, 33, 47279, 0, 0, 0, 0, 0, 18, 40, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Script - Spider Rider credit to players in 40 yd (ARPG pass 31)'),
(5856000, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Glassweb Spider - Script - Despawn');
