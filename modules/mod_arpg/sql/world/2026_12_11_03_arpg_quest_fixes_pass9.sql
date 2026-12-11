-- q6-classic-quests, pass 9 (2026-12-11, overnight). Idempotent.

-- 24695 Ever Watching From Above (Un'Goro, Nablya): the Gorilla Observation Lever (202196) casts 72187, but the credit
--    spell 72186 came only from the scripted gorilla test. Pulling the lever now gives "Gorilla Observation" (38519).
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 72187;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(72187, 38519, 0, '24695 Ever Watching From Above: Gorilla Observation Lever pulled = gorilla observed');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 11595 The Defense of Warsong Hold (Borean Tundra, Horde): live on Wowhead, had no giver / hand-in here.
--    TDB links: High Overlord Saurfang (25256) gives it, Overlord Razgor (25279) takes it; both are spawned.
DELETE FROM `creature_queststarter` WHERE `id` = 25256 AND `quest` = 11595;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (25256, 11595);
DELETE FROM `creature_questender` WHERE `id` = 25279 AND `quest` = 11595;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (25279, 11595);

-- Vehicle quests whose kills only counted from the vehicle (turret, artillery, abomination, possessed elemental, wyrm
-- ride): a normal kill of the same creature counts (arpg_quest_kill_credit, killer + group in 100 yd).
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (13264, 13276, 13288, 13289, 28497, 27990, 26154, 13003);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
-- That's Abominable! (Icecrown, 4 copies): the abomination's explosion is not scripted.
(31142, 13264, 31743, 1, '13264 That''s Abominable!: Icy Ghoul killed = exploded'),
(31147, 13264, 32168, 1, '13264 That''s Abominable!: Vicious Geist killed = exploded'),
(31142, 13276, 31743, 1, '13276 That''s Abominable!: Icy Ghoul killed = exploded'),
(31147, 13276, 32168, 1, '13276 That''s Abominable!: Vicious Geist killed = exploded'),
(31142, 13288, 31743, 1, '13288 That''s Abominable!: Icy Ghoul killed = exploded'),
(31147, 13288, 32168, 1, '13288 That''s Abominable!: Vicious Geist killed = exploded'),
(31142, 13289, 31743, 1, '13289 That''s Abominable!: Icy Ghoul killed = exploded'),
(31147, 13289, 32168, 1, '13289 That''s Abominable!: Vicious Geist killed = exploded'),
-- 28497 Fire From the Sky (Uldum): 100 infantrymen from the artillery; on foot one kill = 5.
(48629, 28497, 48859, 5, '28497 Fire From the Sky: Schnottz Infantryman killed = 5 (artillery not scripted)'),
(48713, 28497, 48859, 5, '28497 Fire From the Sky: Schnottz Infantryman killed = 5 (artillery not scripted)'),
-- 27990 Battlezone (Uldum): 7 Decrepit Watchers from the siege tank turret.
(47385, 27990, 47778, 1, '27990 Battlezone: Decrepit Watcher killed = obliterated'),
(47546, 27990, 47778, 1, '27990 Battlezone: Decrepit Watcher killed = obliterated'),
-- 26154 Twilight Extermination (Deepholm): "possess a Bound Torrent" - the first Twilight Devotee kill counts for it.
(42280, 26154, 42343, 1, '26154 Twilight Extermination: Twilight Devotee killed = Bound Torrent possessed'),
(42281, 26154, 42343, 1, '26154 Twilight Extermination: Twilight Devotee killed = Bound Torrent possessed'),
-- 13003 Thrusting Hodir's Spear (Storm Peaks): the wyrm ride is not scripted; killing a Wild Wyrm counts.
(30275, 13003, 30415, 1, '13003 Thrusting Hodir''s Spear: Wild Wyrm killed');

-- 27990 Battlezone: "Returned to Schnottz" (47898) = talk to Commander Schnottz (47940, the hand-in).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 47940 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 47940 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(47940, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 47898, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Commander Schnottz - On Gossip Hello - Quest Credit Returned to Schnottz (27990)');

-- 12326 Steamtank Surprise (Dragonblight): the Alliance Steam Tank is not scripted and the Plague Wagons (27607) are
--    immune to players. On foot: walking up to a wagon sabotages it (once per wagon), and walking into Wintergarde
--    Mausoleum (4246, where Ambo Cash takes the quest) counts as dropping off the 7th Legion Elite.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 12326;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(27607, 8, 12326, 27625, 0, 1, '12326 Steamtank Surprise: next to a Plague Wagon = sabotaged');
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` = 12326;
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(4246, 12326, 27588, '12326 Steamtank Surprise: Wintergarde Mausoleum reached = 7th Legion Elite dropped off');
