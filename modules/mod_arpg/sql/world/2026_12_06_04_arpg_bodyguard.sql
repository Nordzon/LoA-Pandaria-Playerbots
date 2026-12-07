-- m17-vows: the Bodyguard Vow's creature (owner 2026-12-06: "a Vow that summons a follower ala Warlock demon, with Taunt,
-- Voidwalker-like HP, something for the healers"). A copy of the Voidwalker (1860) with our AI (npc_arpg_bodyguard); level,
-- health, damage and faction are set by the server from the owner (Arpg.Vow.Bodyguard*). Idempotent.
DELETE FROM `creature_template` WHERE `entry` = 1000011;
DROP TEMPORARY TABLE IF EXISTS `arpg_tmp_ct`;
CREATE TEMPORARY TABLE `arpg_tmp_ct` SELECT * FROM `creature_template` WHERE `entry` = 1860;
UPDATE `arpg_tmp_ct` SET `entry` = 1000011, `name` = 'Bodyguard', `subname` = 'Vow', `ScriptName` = 'npc_arpg_bodyguard',
  `AIName` = '', `faction` = 35, `npcflag` = 0, `npcflag2` = 0, `lootid` = 0, `pickpocketloot` = 0, `skinloot` = 0,
  `mingold` = 0, `maxgold` = 0, `minlevel` = 1, `maxlevel` = 1, `unit_class` = 1;
INSERT INTO `creature_template` SELECT * FROM `arpg_tmp_ct`;
DROP TEMPORARY TABLE `arpg_tmp_ct`;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 1000011;
INSERT INTO `creature_template_model` SELECT 1000011, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`
  FROM `creature_template_model` WHERE `CreatureID` = 1860;
-- Summon Bodyguard 910146 (owner 2026-12-07: an 8 s cast to bring it back after a death, 30% of the main resource).
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_bodyguard_summon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (910146, 'spell_arpg_bodyguard_summon');
