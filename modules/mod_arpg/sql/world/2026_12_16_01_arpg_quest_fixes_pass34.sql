-- Quest pass 34 (2026-12-16, unattended): quests the audit missed because their credit NPC is "summoned by a spell" that
-- nothing casts (audit_quests.py --strict, new this pass). Story scenes become talk / walk-up / kill stand-ins (APPROX).
-- Idempotent.

-- Pass credits: coming within range of the NPC with the quest open gives the credit once (World/QuestCredit.cpp), so it
-- works next to NPCs that run C++ (Windblade). Most of these NPCs are the quest's own giver: the credit comes as you take it.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` IN (30188, 31810, 31811, 30145, 29952, 29727, 27431);
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
-- APPROX 30188 / 31810 / 31811 Riding the Skies (Jade Forest): "Join the Order of the Cloud Serpent" (58594, summoned by
-- 111042, no caster: the retail ceremony). Next to Elder Anli (58564, giver and hand-in) = joined.
(58564, 12, 30188, 58594, 0, 1, 'APPROX 30188 Riding the Skies: at Elder Anli = joined the Order'),
(58564, 12, 31810, 58594, 0, 1, 'APPROX 31810 Riding the Skies: at Elder Anli = joined the Order'),
(58564, 12, 31811, 58594, 0, 1, 'APPROX 31811 Riding the Skies: at Elder Anli = joined the Order'),
-- APPROX 30145 Flight Training: Full Speed Ahead: "Follow Instructor Windblade" (58444 via 110736, no caster; no course
-- path in the data). Next to Instructor Windblade (58420) = course completed.
(58420, 12, 30145, 58444, 0, 1, 'APPROX 30145 Full Speed Ahead: at Instructor Windblade = course completed'),
-- APPROX 29952 Broken Dreams (Valley of the Four Winds): "Listen to Chen's story" (56680 via 106605, no caster).
(56133, 10, 29952, 56680, 0, 1, 'APPROX 29952 Broken Dreams: at Chen Stormstout = story heard'),
-- APPROX 29727 SI:7 Report: Take No Prisoners (Krasarang): "Listen to Amber Kearnen's report" (55408 via 103623).
(55283, 10, 29727, 55408, 0, 1, 'APPROX 29727 SI:7 Report: at Amber Kearnen = report heard'),
-- APPROX 27431 Tipping the Balance (Uldum): "Stayed Out of Harrison's Way" (45742 via 85946, no caster: a scene in the
-- Chamber of the Stars, where Harrison Jones 45296 stands).
(45296, 12, 27431, 45742, 0, 1, 'APPROX 27431 Tipping the Balance: at Harrison Jones = scene done');

-- Area credits (only on entering the area).
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (29919, 30172);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
-- APPROX 29919 Great Minds Drink Alike: escort Chen and Li Li to the brewery (56571 via 106324, no caster, no escort path):
-- reaching the Stormstout Brewery grounds (area 6001, where Mudmug, the hand-in, stands) = escorted.
(6001, 29919, 56571, 'APPROX 29919 Great Minds Drink Alike: reached the Stormstout Brewery'),
-- APPROX 30172 Barreling Along: lead Mudmug back to Halfhill (58341 via 110431 / 111707, no caster): entering Halfhill
-- (area 5957, Chen the hand-in) = Mudmug brought back. Taken inside Halfhill: step out and back in.
(5957, 30172, 58341, 'APPROX 30172 Barreling Along: reached Halfhill');

-- APPROX 25441 Vortex (Shimmering Expanse): the Globes of Tumultuous Water (75564: missile -> 75112) never trap anything
-- here (credit spells 75574 / 75575 have no caster). Killing Swarming Serpents (40280, 153 spawns) counts instead.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 25441;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(40280, 25441, 40277, 1, 'APPROX 25441 Vortex: a Swarming Serpent killed = trapped');

-- 30485 / 31362 Last Piece of the Puzzle (Jade Forest): Cho Family Heirloom (80071, spell 114245 = script effect, no
-- script) used within 20 yd of the Cho Family Shrine (gameobject 213652) -> Meditation Bunny credit 59415 (pass 33's
-- near-object rows).
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 114245;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `comment`) VALUES
(114245, 213652, 20, 59415, 1, '30485 / 31362 Last Piece of the Puzzle: Cho''s Heirloom at the Cho Family Shrine');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

-- 28352 Camel Tow (Uldum): Sullah's Camel Harness (67241, spell 94428: dummy on a Wild Camel 51193 at 30% health or less)
-- had no script. SmartAI on the camel: the harness on it = captured (credit 51199 to the player), the camel leaves (despawn,
-- normal respawn). Retail leads it back to Sullah; APPROX: no follower.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 51193 AND `ScriptName` = '' AND `AIName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 51193 AND `source_type` = 0 AND `id` IN (0, 1);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`,
  `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`,
  `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`,
  `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(51193, 0, 0, 1, 8, 0, 100, 0, 94428, 0, 0, 0, 33, 51199, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Wild Camel - On Spellhit Harness - Quest Credit captured (28352, ARPG pass 34 APPROX)'),
(51193, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Wild Camel - Linked - Despawn In 1500 ms (ARPG pass 34)');

-- 30855 The Fall of Shai Hu (Kun-Lai): its giver Waterspeaker Gorai 61065 has no spawn; the spawned Gorai (60973) hands in
-- the previous quest 30828 and this one, so he offers it too (chain push gap, as pass 14).
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (60973, 30855);

-- Test spot for GM test 84: next to Elder Anli (Arboretum).
DELETE FROM `arpg_test_spot` WHERE `name` = 'jade-anli';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('jade-anli', 870, 1565.0, -2570.0, 151.8, 3.9, 'pass 34: Elder Anli, Riding the Skies (30188)');
