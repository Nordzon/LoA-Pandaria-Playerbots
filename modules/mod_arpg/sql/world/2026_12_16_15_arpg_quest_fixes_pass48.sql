-- ARPG quest fixes, pass 48 (2026-12-16, unattended run). Idempotent.

-- 32327 The Darnassus Mission (Alliance, Fanlyr Silverthorn, linked in pass 40): "Find the Cenarion Enclave" credit 68076 comes
--    only from spell 134076 (kill credit, nothing casts it). Entering the Cenarion Enclave (Darnassus area 1658) gives it.
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` = 32327 AND `credit_entry` = 68076;
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(1658, 32327, 68076, '32327 The Darnassus Mission: Cenarion Enclave (Darnassus) reached');

-- 32128 Another One Bites the Dust, correction of pass 47: casting 133144 does not give Valor's Edge's credit here (GM 84: status
--    stayed 3; the spell also plays a scene). APPROX now: the magazine's spell 133552 gives The Defiant (spell credit, no cast) and,
--    next to a Powder Magazine (object, 10 yd), Valor's Edge (near credit). Both tables bound to the script again.
UPDATE `arpg_quest_spell_credit` SET `cast_spell` = 0,
  `comment` = 'APPROX: 32128 Another One Bites the Dust: Powder Magazine used = The Defiant ammunition (Valor''s Edge: near credit)'
  WHERE `spell_id` = 133552;
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 133552;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `event_quest`, `comment`) VALUES
(133552, 216231, 10, 67505, 1, 0, 'APPROX: 32128 Another One Bites the Dust: Powder Magazine used = Valor''s Edge ammunition');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
DELETE FROM `arpg_test_spot` WHERE `name` = 'krasarang-magazine';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('krasarang-magazine', 870, -2501.5, 2243.0, 0.5, 0, 'quest pass 48: Alliance ship deck by the Powder Magazines, 32128');
