-- q6-classic-quests, pass 3 (2026-12-10, owner asleep): Outland quests whose credit had no source.
-- Idempotent. Uses the q4 credit tables (World/QuestCredit).

-- 1. Kill credits (arpg_quest_kill_credit).
--    10369 Arzeth's Demise (Hellfire): the Staff of Dreghood Elders strips his powers (Arzeth the Powerless 20680 is never
--      spawned); killing Arzeth the Merciless (19354) counts.
--    10612 / 10613 The Fel and the Furious (Shadowmoon): retail drives a Fel Reaver to kill 60 Deathforged Infernals; on foot each
--      Deathforged Infernal kill counts 3 (20 kills).
--    10657 Ride the Lightning (Blade's Edge): each Scalewing Serpent kill counts 3 of the 25 absorbed strikes (9 kills).
--    10769 / 10776 Dissension Amongst the Ranks... (Shadowmoon): a Crazed Colossus kill counts (disguise not needed).
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (10369, 10612, 10613, 10657, 10769, 10776);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(19354, 10369, 20680, 1, '10369 Arzeth''s Demise: Arzeth the Merciless killed'),
(21316, 10612, 21959, 3, '10612 The Fel and the Furious: Deathforged Infernal killed = 3'),
(21316, 10613, 21959, 3, '10613 The Fel and the Furious: Deathforged Infernal killed = 3'),
(20749, 10657, 21910, 3, '10657 Ride the Lightning: Scalewing Serpent killed = 3 strikes'),
(19823, 10769, 22051, 1, '10769 Dissension Amongst the Ranks: Crazed Colossus killed'),
(19823, 10776, 22051, 1, '10776 Dissension Amongst the Ranks: Crazed Colossus killed');

-- 2. 10714 On Spirit's Wings (Blade's Edge): retail sends Rexxar's hawk to listen to a Bloodmaul Taskmaster and Soothsayer;
--    coming within 20 yd of either with the quest open = the chatter overheard.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 10714;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `comment`) VALUES
(22160, 20, 10714, 22383, 0, '10714 On Spirit''s Wings: near a Bloodmaul Taskmaster'),
(22384, 20, 10714, 22383, 0, '10714 On Spirit''s Wings: near a Bloodmaul Soothsayer');

-- 3. 10271 Getting Down to Business (Netherstorm, Celestial Ridge): the Essence Gatherer (69825, spell 98592) used within 15 yd of a
--    Nether Drake / Nether Dragon = 1 of 8 charges.
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 98592;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(98592, 18877, 15, 53236, '10271 Getting Down to Business: Essence Gatherer on a Nether Drake'),
(98592, 20332, 15, 53236, '10271 Getting Down to Business: Essence Gatherer on a Nether Dragon');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
