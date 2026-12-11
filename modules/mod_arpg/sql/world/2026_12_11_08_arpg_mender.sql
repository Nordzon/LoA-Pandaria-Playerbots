-- m17-vows: the Mender Vow's creature (owner 2026-12-11: "a healer pet - ranged attacker with one DoT and one big heal,
-- decent AI, mana constrained like a Warlock imp, for DPS that need help with content"). A copy of the Faerie Dragon
-- (39921) with our AI (npc_arpg_mender); level, health, armor, mana and faction are set by the server from the owner
-- (Arpg.Vow.Mender*). Idempotent.
DELETE FROM `creature_template` WHERE `entry` = 1000012;
DROP TEMPORARY TABLE IF EXISTS `arpg_tmp_ct`;
CREATE TEMPORARY TABLE `arpg_tmp_ct` SELECT * FROM `creature_template` WHERE `entry` = 39921;
UPDATE `arpg_tmp_ct` SET `entry` = 1000012, `name` = 'Mender', `subname` = 'Vow', `ScriptName` = 'npc_arpg_mender',
  `AIName` = '', `faction` = 35, `npcflag` = 0, `npcflag2` = 0, `lootid` = 0, `pickpocketloot` = 0, `skinloot` = 0,
  `mingold` = 0, `maxgold` = 0, `minlevel` = 1, `maxlevel` = 1, `unit_class` = 8;
INSERT INTO `creature_template` SELECT * FROM `arpg_tmp_ct`;
DROP TEMPORARY TABLE `arpg_tmp_ct`;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 1000012;
INSERT INTO `creature_template_model` SELECT 1000012, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`
  FROM `creature_template_model` WHERE `CreatureID` = 39921;
-- Summon Mender 910148: an 8 s cast to bring it back after a death (Arpg.Vow.MenderSummonCostPct of the main resource).
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_mender_summon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (910148, 'spell_arpg_mender_summon');
