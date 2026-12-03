-- Owner 2026-12-03 (Morda): "In Defense of Krom'gar Fortress" (26058, Stonetalon) - the Goblin Heavy Guns cannot be mounted.
-- Both gun entries (41894, 41895: two creatures on each of the 4 gun spots) are vehicles (VehicleId 844) but had no click:
-- no npc_spellclick_spells row, no SPELLCLICK npcflag. Neither TCPP nor our upstream scripts this quest.
-- From the spell data: 78286 "Control Goblin Heavy Gun" = the ride (phase aura + CONTROL_VEHICLE on the clicked unit);
-- 78295 "Rocket Blast" ("One shot, one kill") = the gun's action-bar spell, a missile (78294) doing area damage at the aimed
-- spot. Kill credit for 42016 Flying Machines / 42017 Wing Commanders (riding the 42015 Bombers) is the normal kill credit.
-- Click allowed only while 26058 is in the log. Idempotent.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (41894, 41895);
UPDATE `creature_template` SET `spell1` = 78295 WHERE `entry` IN (41894, 41895);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (41894, 41895) AND `spell_id` = 78286;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(41894, 78286, 1, 0),
(41895, 78286, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (41894, 41895) AND `SourceEntry` = 78286;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
    `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
    `ScriptName`, `Comment`) VALUES
(18, 41894, 78286, 0, 0, 9, 0, 26058, 0, 0, 0, 0, 0, '', 'mod_arpg: Goblin Heavy Gun click needs 26058 active'),
(18, 41895, 78286, 0, 0, 9, 0, 26058, 0, 0, 0, 0, 0, '', 'mod_arpg: Goblin Heavy Gun click needs 26058 active');
