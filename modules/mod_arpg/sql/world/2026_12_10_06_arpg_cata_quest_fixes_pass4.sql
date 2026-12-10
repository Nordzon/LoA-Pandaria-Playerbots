-- q6-classic-quests, pass 4 (2026-12-10, owner asleep): Cataclysm-zone quests whose credit had no source.
-- Idempotent. Uses the q4 credit tables (World/QuestCredit).

-- 1. Item spells used near an NPC (arpg_quest_spell_near_credit).
--    25888 / 26008 Decompression (Vashj'ir, The Clutch): Moanah's Breathstone (56169, spell 77671) within 10 yd of an Imprisoned
--      Soldier (41548) = 1 of 10 rescued.
--    25907 Slave Labor (Vashj'ir): Duarn's Rope (56178, spell 77664) within 10 yd of an Enslaved Pearl Miner = 1 of 8 saved.
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` IN (77671, 77664);
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(77671, 41548, 10, 41533, '25888/26008 Decompression: Breathstone on an Imprisoned Soldier'),
(77664, 41494, 10, 41555, '25907 Slave Labor: Duarn''s Rope on an Enslaved Alliance Pearl Miner'),
(77664, 41495, 10, 41555, '25907 Slave Labor: Duarn''s Rope on an Enslaved Horde Pearl Miner');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 2. 28351 Unlimited Potential (Uldum): the Reinforced Cage item is missing here; a Cavorting Pygmy kill counts as captured.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 28351;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(51217, 28351, 51188, 1, '28351 Unlimited Potential: Cavorting Pygmy subdued');

-- 3. Gossip credits (only with the quest taken; conditions source 22 below).
--    25753 / 25964 Fallen But Not Forgotten (Vashj'ir): talking to an Injured Assault Volunteer (41784) rescues them (credit
--      41281), then they leave (despawn 2 s, back at respawn).
--    26621 Insurrection (Twilight Highlands): talking to a Dragonmaw Worker (43577) / Merchant (43578) arms them (credit 43654),
--      then they leave to join the fight.
--    26538 Emergency Aid (Twilight Highlands): talking to Gregor, the medicine man in Dragonmaw Port (43580 / 43191) = found.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (41784, 43577, 43578, 43580, 43191) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 41784 AND `id` IN (50, 51);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (43577, 43578, 43580, 43191);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41784, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 41281, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Assault Volunteer - On Gossip Hello - Quest Credit rescued (25753/25964)'),
(41784, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Assault Volunteer - On Gossip Hello - Despawn in 2 s (rescued)'),
(43577, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 43654, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Worker - On Gossip Hello - Quest Credit armed (26621)'),
(43577, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 41, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Worker - On Gossip Hello - Despawn in 3 s (armed, joins the fight)'),
(43578, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 43654, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Merchant - On Gossip Hello - Quest Credit armed (26621)'),
(43578, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 41, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Merchant - On Gossip Hello - Despawn in 3 s (armed, joins the fight)'),
(43580, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 43212, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Gregor - On Gossip Hello - Quest Credit medicine man found (26538)'),
(43191, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 43212, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Gregor - On Gossip Hello - Quest Credit medicine man found (26538)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND ((`SourceEntry` = 41784 AND `SourceGroup` IN (51, 52)) OR (`SourceEntry` IN (43577, 43578) AND `SourceGroup` IN (1, 2)));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 51, 41784, 0, 0, 9, 0, 25753, 0, 0, 0, 0, 0, '', 'Volunteer credit with 25753'),
(22, 51, 41784, 0, 1, 9, 0, 25964, 0, 0, 0, 0, 0, '', 'Volunteer credit with 25964'),
(22, 52, 41784, 0, 0, 9, 0, 25753, 0, 0, 0, 0, 0, '', 'Volunteer despawn with 25753'),
(22, 52, 41784, 0, 1, 9, 0, 25964, 0, 0, 0, 0, 0, '', 'Volunteer despawn with 25964'),
(22, 1, 43577, 0, 0, 9, 0, 26621, 0, 0, 0, 0, 0, '', 'Worker credit with 26621'),
(22, 2, 43577, 0, 0, 9, 0, 26621, 0, 0, 0, 0, 0, '', 'Worker despawn with 26621'),
(22, 1, 43578, 0, 0, 9, 0, 26621, 0, 0, 0, 0, 0, '', 'Merchant credit with 26621'),
(22, 2, 43578, 0, 0, 9, 0, 26621, 0, 0, 0, 0, 0, '', 'Merchant despawn with 26621');
