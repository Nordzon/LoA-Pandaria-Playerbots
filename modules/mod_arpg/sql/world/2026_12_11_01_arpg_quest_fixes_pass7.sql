-- q6-classic-quests, pass 7 (2026-12-11, overnight): Cataclysm / Outland quests whose giver or hand-in NPC was missing.
-- Idempotent: deletes our hand-spawn guids and credit rows first.

-- Spawns from TrinityCore TDB 1210 coordinates (hand range 9200100-199).
DELETE FROM `creature` WHERE `guid` IN (9200132, 9200133, 9200134);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`,`wander_distance`) VALUES
-- 26709 The Stone Throne (giver), Deepholm Temple of Earth: Therazane
(9200132, 43792, 646, 5042, 5303, 1, 1, 980.097, 514.964, -49.2515, 0.384, 300, 0, 0),
-- 26833 Word In Stone (hand-in) / 26875 Undying Twilight (giver), Temple of Earth: Maruut Stonebinder
(9200133, 43818, 646, 5042, 5303, 1, 1, 995.613, 521.274, -49.2591, 0.209, 300, 0, 0),
-- 10944 The Secret Compromised (giver), Serpentshrine Cavern entrance: Seer Olum
(9200134, 22820, 548, 3607, 3607, 1, 1, 451.099, -544.984, -7.46327, 0.1745, 300, 0, 0);

-- 24591 Changing of the Gar'dul (Southern Barrens): hand-in Warlord Bloodhilt (TDB link; he stands on the tower top).
DELETE FROM `creature_questender` WHERE `id` = 37837 AND `quest` = 24591;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (37837, 24591);
-- The tower talk (Bloodhilt kills Gar'dul) is a script we do not have: walking up to Gar'dul on the tower top gives
-- "Go to the Top of the Tower", then "Gar'dul Relieved of Command".
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 24591;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(37811, 12, 24591, 37843, 0, 1, '24591 Changing of the Gar''dul: reach Gar''dul on the tower top'),
(37811, 12, 24591, 37811, 264766, 1, '24591 Changing of the Gar''dul: Gar''dul relieved after the tower top');

-- 12557 Lab Work (Zul'Drak): Withered Batwing and Muddy Mire Maggots give their credit on use (SmartAI); Amberseed and
--    Chilled Serpent Mucus had no script. Same pattern: on use -> quest credit to the player.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (190459, 190462);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (190459, 190462) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(190459, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 28295, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Amberseed - On Use - Quest Credit Amberseed (12557)'),
(190462, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 28296, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chilled Serpent Mucus - On Use - Quest Credit Chilled Serpent Mucus (12557)');

-- 27646 Finding Beak (Twilight Highlands): pass 5 gave the two cellars an area credit for Dunwald Hovel (5485); the third
--    objective "Search the buildings in eastern Dunwald Hovel" (46601, no bunny anywhere) now counts there too.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` = 27646 AND `credit_entry` = 46601;
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5485, 27646, 46601, '27646 Finding Beak: Dunwald Hovel = eastern buildings searched');

-- Quest items whose use spell had no script (the credit came from a scripted event we do not have): using the item gives
-- the objective. Re-bind spell_arpg_quest_credit afterwards.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (65751, 89314, 80462);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(65751, 34631, 0, '13988 A Growing Problem: Tonga''s Totem used = Tonga''s Eyes taken to Thunderhead Summit (no subzone for it)'),
(89314, 46283, 0, '27669 Do the Honors: Orbs of the Stars used = Obelisk of the Stars reactivated'),
(80462, 43038, 0, '26377 Unsolid Ground: Jade Crystal Cluster shattered = Agitated Tunneler lured');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
