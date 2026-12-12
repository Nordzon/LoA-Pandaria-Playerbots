-- Quest pass 22 (2026-12-12): "Rise of the Zandalari" (Stranglethorn, level 85, Alliance + Horde copies). Every step got its
-- credit from a scripted Bwemba scene (phase spell, follower, ritual) that is not scripted here. APPROX per step below.
-- Reaching a place (AreaTable ids, map 0):
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (29104, 29222, 29133, 29236, 29151, 29238);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5320, 29104, 52678, '29104 Spirits Are With Us: reach Fort Livingston = bonfire prepared (APPROX)'),
(5320, 29222, 52678, '29222 Spirits Are With Us: reach Fort Livingston = bonfire prepared (APPROX)'),
(5408, 29133, 52762, '29133 To the Digsite: reach the Explorers'' League Digsite'),
(1739, 29236, 52762, '29236 To Hardwrench Hideaway: reach Hardwrench Hideaway'),
(5408, 29151, 52882, '29151 Bad Supplies: at the Digsite = supplies checked, Zanzil shows himself (APPROX)'),
(1739, 29238, 52882, '29238 Bad Supplies: at Hardwrench Hideaway = supplies checked (APPROX)');
-- Walking up to an NPC:
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (29100, 29219, 29116, 29118, 29228, 29229);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(52234, 15, 29100, 52930, 0, 1, '29100 Bwemba''s Spirit: find Bwemba in Stranglethorn (APPROX)'),
(52234, 15, 29219, 52930, 0, 1, '29219 Bwemba''s Spirit: find Bwemba in Stranglethorn (APPROX)'),
(52371, 20, 29116, 52911, 0, 1, '29116 Follow That Cat: find Grent in Mauti''s lair (APPROX)'),
(52371, 20, 29118, 52911, 0, 1, '29118 Follow That Cat: find Grent in Mauti''s lair (APPROX)'),
(52371, 20, 29228, 52911, 0, 1, '29228 Follow That Cat: find Grent in Mauti''s lair (APPROX)'),
(52371, 20, 29229, 52911, 0, 1, '29229 Follow That Cat: find Grent in Mauti''s lair (APPROX)');
-- Kills:
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (29120, 29230, 29150, 29237);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(52372, 29120, 52384, 1, '29120 Mauti: Mauti killed = Bwemba inspects the cat (APPROX)'),
(52372, 29230, 52384, 1, '29230 Mauti: Mauti killed = Bwemba inspects the cat (APPROX)'),
(52870, 29150, 52623, 1, '29150 Voodoo Zombies: Digsite Zombie Survivor put down = rescued (APPROX)'),
(53011, 29237, 52623, 1, '29237 Voodoo Zombies: Hideaway Zombie put down = rescued (APPROX)');
-- 29103 / 29221 Serpents and Poison: the Fort Livingston Adventurers' click spell 99467 had no handler: it now heals = credit.
DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` = 99467;
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(99467, 52307, 0, '29103 / 29221 Serpents and Poison: click a poisoned Fort Livingston Adventurer = healed');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;
