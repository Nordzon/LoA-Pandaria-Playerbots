-- q6-classic-quests, pass 3 (2026-12-10, owner asleep): Northrend quest items whose credit was never scripted.
-- Idempotent. Uses the q4 credit tables (World/QuestCredit).

-- 1. Item spells on a corpse: casting gives the credit.
--    12813 From Their Corpses, Rise! (Icecrown): Darkmender's Tincture (52741) on a Scarlet Onslaught corpse = 1 of 10.
--    12995 Leave Our Mark (Icecrown): Ebon Blade Banner (23301) on a vrykul corpse = 1 of 15.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (52741, 23301);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(52741, 29398, 0, '12813 From Their Corpses, Rise!: Darkmender''s Tincture on a corpse'),
(23301, 30220, 0, '12995 Leave Our Mark: Ebon Blade Banner on a vrykul corpse');

-- 2. Item spells on a living NPC: used within range of the NPC gives its credit.
--    11653 Hah... You're Not So Big Now! (Borean Tundra): Shortening Blaster (51912) on a Magmoth Crusher / Mate of Magmothregar.
--    12260 The Perfect Dissemblance (Dragonblight): Banshee's Magic Mirror (48679) on an Onslaught Raven Priest.
--    12273 The Denouncement (Dragonblight): Rod of Compulsion (48712) on Commander Jordan, Lead Cannoneer Zierhut, Blacksmith
--      Goodman and Stable Master Mercer (both copies of each where two exist).
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` IN (51912, 48679, 48712);
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `comment`) VALUES
(51912, 25434, 25, 25505, '11653 Hah... You''re Not So Big Now!: Shortening Blaster on a Magmoth Crusher'),
(51912, 25432, 25, 25505, '11653 Hah... You''re Not So Big Now!: Shortening Blaster on a Mate of Magmothregar'),
(48679, 27202, 25, 27419, '12260 The Perfect Dissemblance: Magic Mirror on an Onslaught Raven Priest'),
(48712, 27237, 20, 27426, '12273 The Denouncement: Rod of Compulsion on Commander Jordan'),
(48712, 28556, 20, 27426, '12273 The Denouncement: Rod of Compulsion on Commander Jordan'),
(48712, 27235, 20, 27427, '12273 The Denouncement: Rod of Compulsion on Lead Cannoneer Zierhut'),
(48712, 27234, 20, 27428, '12273 The Denouncement: Rod of Compulsion on Blacksmith Goodman'),
(48712, 28551, 20, 27428, '12273 The Denouncement: Rod of Compulsion on Blacksmith Goodman'),
(48712, 27236, 20, 27429, '12273 The Denouncement: Rod of Compulsion on Stable Master Mercer'),
(48712, 28555, 20, 27429, '12273 The Denouncement: Rod of Compulsion on Stable Master Mercer');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 3. 12557 Lab Work (Zul'Drak, Heb'Valok): opening the Muddy Mire Maggots (190478) / Withered Batwing (190473) containers in the
--    lab gives the find credits (retail's credit spells 51227 / 51226 had no source).
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (190478, 190473) AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (190478, 190473) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190478, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 28293, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Muddy Mire Maggots - On Use - Quest Credit Muddy Mire Maggot (12557)'),
(190473, 1, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 28294, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Batwing - On Use - Quest Credit Withered Batwing (12557)');
