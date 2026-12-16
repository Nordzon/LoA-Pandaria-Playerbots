-- Quest pass 37 (2026-12-16, unattended). Idempotent.
--
-- 32139 Stacked! (Horde, Domination Point, Krasarang): the 24 Domination Point Lumber piles (gameobject 216177) cast 133818
-- on use, a dummy whose script would give "Stack 'Em High!" credit 67909 (spell 133821, nothing casts it here). Using a
-- pile now gives one of the 9.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 133818;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(133818, 67909, 0, '32139 Stacked!: Domination Point Lumber picked up = 1 of 9');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 11537 / 11538 The Battle Must Go On (Isle of Quel'Danas): the Shattered Sun Banner (34414, spell 45030 = dummy on the
-- Emissary of Hate's corpse + banner object) had no script, so "Emissary of Hate impaled" (25065) never came.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 45030;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(45030, 25065, 0, '11537 / 11538 The Battle Must Go On: Shattered Sun Banner planted in the Emissary of Hate = impaled');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
