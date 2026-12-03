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

-- Owner 2026-12-03 10:00: bombers visible outside the gun, gone once seated. 78286 also puts rider and gun into phase 170
-- (SPELL_AURA_PHASE, misc B 170), so the attack wave must live there: Gnomish Bombers (42015, Wing Commander 42017 rides
-- each as accessory) and Flying Machines (42016) around Krom'gar Fortress. Like retail, only gunners see them.
-- 10:10: still empty. Logged phase shift while seated: player mask=0x2 ids=169,170 - the gun's phase aura also has misc A 2,
-- which this core applies as phase MASK 2 to the gun, and the seated player takes the vehicle's mask. So the wave needs
-- mask 2 as well as phase 170.
UPDATE `creature` SET `phaseMask` = 2, `phaseId` = 170, `phaseGroup` = 0 WHERE `id` IN (42015, 42016) AND `map` = 1;

-- Owner 2026-12-03 10:20: waves visible + guns fire, but (a) two guns per spot (41894 facing random ways, 41895 facing the
-- attack) - keep the 4 front-facing 41895; (b) rockets kill nothing: the gun has UNIT_FLAG_IMMUNE_TO_NPC (512), so its
-- Rocket Blast may not hit NPCs (Unit::_IsValidAttackTarget) - keep only IMMUNE_TO_PC (256); (c) no Wing Commander credit:
-- 42017 rides each Bomber as an accessory and never dies itself - a Bomber kill now also credits 42017 to its tapper (the
-- Bomber's own KillCredit1 42016 already counts as a Flying Machine); (d) 15 + 25 kills need a faster supply: 30 s respawn.
DELETE FROM `creature_addon` WHERE `guid` IN (SELECT `guid` FROM (SELECT `guid` FROM `creature` WHERE `id` = 41894 AND `map` = 1) t);
DELETE FROM `creature` WHERE `id` = 41894 AND `map` = 1;
UPDATE `creature_template` SET `unit_flags` = 256 WHERE `entry` = 41895;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 42015 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 42015 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
    `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
    `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(42015, 0, 0, 0, 6, 0, 100, 0, 0, 0, 0, 0, 33, 42017, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
 'mod_arpg: Gnomish Bomber - on death - Wing Commander kill credit to the tapper (26058)');
UPDATE `creature` SET `spawntimesecs` = 30 WHERE `id` IN (42015, 42016) AND `map` = 1;

-- Owner 2026-12-03 10:35: direct hits explode on the Bombers but do no damage. The phase aura gives phase id 170 to players
-- only (AuraEffect::HandlePhase: creatures just take mask = misc A 2), so the gun - the caster of the Rocket Blast
-- explosion (78294, TARGET_UNIT_DEST_AREA_ENEMY) - has mask 2 and no phase ids and its area search skips units in 170.
-- Mask 2 alone is enough: seated player (mask 2, ids 169,170), gun (mask 2) and wave (mask 2, no ids) all match; anyone
-- outside a gun (mask 1) still doesn't see the wave.
UPDATE `creature` SET `phaseId` = 0 WHERE `id` IN (42015, 42016) AND `map` = 1;
-- Same report: Bomber faction 2102 is hostile to players only (hostile mask 1), not to the gun's faction 29 (Horde, mask 4), so
-- the gun's explosion (enemy area search) skips Bombers. Give them the Flying Machines' faction 84 (hostile to Horde).
UPDATE `creature_template` SET `faction` = 84 WHERE `entry` = 42015;
-- Owner 2026-12-03 10:58: "increase the spawn speed of everything by about 30%": 30 s -> 23 s.
UPDATE `creature` SET `spawntimesecs` = 23 WHERE `id` IN (42015, 42016) AND `map` = 1;
-- Owner 2026-12-03 11:03: the guns vanish after dismounting (they keep the gunners' mask 2 while the player is back in 1).
-- Spawn them in both masks so they stay visible either way.
UPDATE `creature` SET `phaseMask` = 3 WHERE `id` = 41895 AND `map` = 1;
