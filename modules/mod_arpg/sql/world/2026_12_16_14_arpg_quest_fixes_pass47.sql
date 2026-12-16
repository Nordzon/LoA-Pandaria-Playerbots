-- ARPG quest fixes, pass 47 (2026-12-16, unattended run). Idempotent.

-- 32128 Another One Bites the Dust (Horde, Krasarang): destroy the reserve ammunition of the Alliance ships Valor's Edge (credit
--    67505, spell 133144) and The Defiant (credit 67566, spell 133163 / 133284). The Powder Magazines 216231 (goober for 32128) are
--    spawned on one ship deck only (-2505, 2240, by the Bomb Wagons, pass 45) and cast 133552 (script dummy + 4 s timer that
--    picks the ship's credit in retail; no script here).
--    APPROX: using a Powder Magazine gives The Defiant's credit and casts 133144, whose own kill-credit effect gives Valor's Edge.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 133552;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(133552, 67566, 133144, 'APPROX: 32128 Another One Bites the Dust: Powder Magazine used = The Defiant + (cast 133144) Valor''s Edge ammunition');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
