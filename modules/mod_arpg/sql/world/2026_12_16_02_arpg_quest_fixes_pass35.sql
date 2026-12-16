-- Quest pass 35 (2026-12-16, unattended): Unyielding Fists trials at Master Bruised Paw (Kun-Lai Summit). Idempotent.
--
-- APPROX: 29984 Trial of Bamboo (3 strikes), 29987 Trial of Wood (4), 29989 Trial of Stone (5). Retail: Bruised Paw
-- puts the player on a timed "strike!" action button (spells 106697 / 106983 from a script we do not have) aimed at the
-- Stack of Bamboo Reeds / Wooden Planks / Stone Blocks; each good strike = Unyielding Fist credit 56738.
-- Here: the three stack creatures stand on the stack objects next to Bruised Paw (they were never spawned), can be
-- attacked (faction 7) and stay passive; each hit by a player who holds that trial gives one 56738 credit and the
-- stack resets (evade = full health, out of combat). Other trials' stacks give nothing (conditions).
UPDATE `creature_template` SET `faction` = 7, `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` IN (56797, 56800, 56801);

DELETE FROM `creature` WHERE `guid` IN (9200201, 9200202, 9200203);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(9200201, 56797, 870, 1, 1, 253.927, 1958.36, 162.053, 0.4887, 30),   -- Stack of Bamboo Reeds on gameobject 209957
(9200202, 56800, 870, 1, 1, 252.694, 1962.79, 162.105, 0,      30),   -- Stack of Wooden Planks on 209958
(9200203, 56801, 870, 1, 1, 253.788, 1966.78, 162.121, 5.7421, 30);   -- Stack of Stone Blocks on 209959

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (56797, 56800, 56801) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(56797, 0, 0, 0, 63, 0, 100, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Bamboo Reeds - On Just Created - Set Passive (APPROX 29984)'),
(56797, 0, 1, 2, 32, 0, 100, 0, 1, 100000000, 1000, 1000, 33, 56738, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Stack of Bamboo Reeds - On Damaged - Unyielding Fist credit to striker (APPROX 29984)'),
(56797, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Bamboo Reeds - Linked - Evade (reset)'),
(56800, 0, 0, 0, 63, 0, 100, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Wooden Planks - On Just Created - Set Passive (APPROX 29987)'),
(56800, 0, 1, 2, 32, 0, 100, 0, 1, 100000000, 1000, 1000, 33, 56738, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Stack of Wooden Planks - On Damaged - Unyielding Fist credit to striker (APPROX 29987)'),
(56800, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Wooden Planks - Linked - Evade (reset)'),
(56801, 0, 0, 0, 63, 0, 100, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Stone Blocks - On Just Created - Set Passive (APPROX 29989)'),
(56801, 0, 1, 2, 32, 0, 100, 0, 1, 100000000, 1000, 1000, 33, 56738, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Stack of Stone Blocks - On Damaged - Unyielding Fist credit to striker (APPROX 29989)'),
(56801, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Stack of Stone Blocks - Linked - Evade (reset)');

-- Only the stack of the trial the striker holds counts (condition 9 QUEST_TAKEN on the invoker, SMART_EVENT source 22).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (56797, 56800, 56801);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 2, 56797, 0, 0, 9, 0, 29984, 0, 0, 0, 0, 0, '', 'Stack of Bamboo Reeds credits only with Trial of Bamboo taken'),
(22, 2, 56800, 0, 0, 9, 0, 29987, 0, 0, 0, 0, 0, '', 'Stack of Wooden Planks credits only with Trial of Wood taken'),
(22, 2, 56801, 0, 0, 9, 0, 29989, 0, 0, 0, 0, 0, '', 'Stack of Stone Blocks credits only with Trial of Stone taken');

-- APPROX: 30827 What Lies Beneath (Kun-Lai Summit). The three totems already credit on click (TDB SmartAI); "Speak to
-- Yalia" (65256) and "Ritual completed" (61015, the retail ritual event with Yalia) had no source. Here: talking to Yalia
-- Sagewhisper (60864) with the quest gives "Speak to Yalia"; talking to her again once all three totems are lit
-- (condition 48 on objectives 265826-265828) completes the ritual. Retail plays a short ceremony instead.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 60864 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 60864 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(60864, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 65256, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Yalia Sagewhisper - On Gossip Hello - Speak to Yalia credit (APPROX 30827)'),
(60864, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 61015, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Yalia Sagewhisper - On Gossip Hello - Ritual completed once the totems are lit (APPROX 30827)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 60864 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 1, 60864, 0, 0, 9, 0, 30827, 0, 0, 0, 0, 0, '', 'Yalia: Speak credit only with What Lies Beneath taken'),
(22, 2, 60864, 0, 0, 9, 0, 30827, 0, 0, 0, 0, 0, '', 'Yalia: ritual only with What Lies Beneath taken'),
(22, 2, 60864, 0, 0, 48, 0, 265826, 0, 0, 0, 0, 0, '', 'Yalia: ritual needs Totem of Kindness lit'),
(22, 2, 60864, 0, 0, 48, 0, 265827, 0, 0, 0, 0, 0, '', 'Yalia: ritual needs Totem of Tranquility lit'),
(22, 2, 60864, 0, 0, 48, 0, 265828, 0, 0, 0, 0, 0, '', 'Yalia: ritual needs Totem of Serenity lit');

-- APPROX: 27905 Tailgunner! (Uldum). Retail: Harrison Jones flies you off the Obelisk of the Sun in a Schnottz bomber,
-- you man the tail gun, and the landing gives "Escaped the Obelisk of the Sun" (47054, spell 89407 from the vehicle
-- script we do not have). Here: talking to Harrison Jones on the obelisk (46978) with the quest gives the credit and
-- teleports you to his landing spot next to the other Harrison Jones (48082), who takes the quest. No dogfight.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 46978 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 46978 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(46978, 0, 0, 1, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47054, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Harrison Jones - On Gossip Hello - Escaped the Obelisk credit (APPROX 27905)'),
(46978, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 62, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, -9751.5, -940.0, 106.9, 2.3, 'Harrison Jones - Linked - Teleport to the landing (APPROX 27905)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 46978 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
  `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`,
  `ScriptName`, `Comment`) VALUES
(22, 1, 46978, 0, 0, 9, 0, 27905, 0, 0, 0, 0, 0, '', 'Harrison Jones: escape only with Tailgunner! taken');

-- APPROX: 29272 Need... Water... Badly... (Molten Front). Retail: Anren Shadowseeker (53233) is escorted to the front of
-- the cave (53234 credit from the escort script, path unknown here). Here: accepting the quest from Anren credits the
-- escort; hand it in to Tholo Whitehoof as usual.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 53233 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 53233 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`,
  `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(53233, 0, 0, 0, 19, 0, 100, 0, 29272, 0, 0, 0, 33, 53234, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Anren Shadowseeker - On Quest Accepted - Escort credit (APPROX 29272)');

-- 25218 Undersea Inflation (Abyssal Depths): Sambino's Air Balloon (item 54608, spell 75346: dummy + "activate object")
-- is filled at an Air Source (gameobject 202887, the air bubble streams) -> Sambino's Air Balloon credit 40399 (retail
-- 75386 from a script we do not have). TDB also has a spell condition demanding that the CASTER be creature 40399, so
-- no player could use the balloon at all: dropped (it was meant for the spell's target).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceEntry` = 75346;
DELETE FROM `arpg_quest_spell_near_credit` WHERE `spell_id` = 75346;
INSERT INTO `arpg_quest_spell_near_credit` (`spell_id`, `creature_entry`, `range`, `credit_entry`, `is_object`, `event_quest`, `comment`) VALUES
(75346, 202887, 8, 40399, 1, 0, '25218 Undersea Inflation: Sambino''s Air Balloon filled at an Air Source');
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`
UNION SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_near_credit`;

DELETE FROM `arpg_test_spot` WHERE `name` = 'abyssal-air';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('abyssal-air', 0, -5853.0, 4646.0, -515.0, 0, 'quest pass 35: next to an Air Source (202887) near The Great Sambino, 25218');

-- 29886 Zen Healing (Jade Forest): its hand-in Mishka (56227) had npcflag 80 (no gossip, no quest giver), so the quest
-- could not be handed in. TDB template: 83.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 3 WHERE `entry` = 56227;

-- APPROX: A Worthy Challenge (9 MoP dungeons, Alliance + Horde, 18 quests). Retail credit (66951-66959) comes from
-- finishing the dungeon in Challenge Mode, which we do not run. Here: killing the dungeon's last boss (any difficulty) counts.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (31520, 31998, 31519, 32000, 31522, 32001, 31524, 32003, 31525, 32004, 31526, 32005, 31527, 32006, 31528, 32007, 31523, 32002);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(56439, 31520, 66951, 1, '31520 A Worthy Challenge: Temple of the Jade Serpent - Sha of Doubt killed (APPROX)'),
(56439, 31998, 66951, 1, '31998 A Worthy Challenge: Temple of the Jade Serpent - Sha of Doubt killed (APPROX)'),
(59479, 31519, 66952, 1, '31519 A Worthy Challenge: Stormstout Brewery - Yan-Zhu the Uncasked killed (APPROX)'),
(59479, 32000, 66952, 1, '32000 A Worthy Challenge: Stormstout Brewery - Yan-Zhu the Uncasked killed (APPROX)'),
(56719, 31522, 66953, 1, '31522 A Worthy Challenge: Shado-Pan Monastery - Sha of Violence killed (APPROX)'),
(56719, 32001, 66953, 1, '32001 A Worthy Challenge: Shado-Pan Monastery - Sha of Violence killed (APPROX)'),
(56877, 31524, 66954, 1, '31524 A Worthy Challenge: Gate of the Setting Sun - Raigonn killed (APPROX)'),
(56877, 32003, 66954, 1, '32003 A Worthy Challenge: Gate of the Setting Sun - Raigonn killed (APPROX)'),
(62205, 31525, 66955, 1, '31525 A Worthy Challenge: Siege of Niuzao Temple - Wing Leader Ner''onok killed (APPROX)'),
(62205, 32004, 66955, 1, '32004 A Worthy Challenge: Siege of Niuzao Temple - Wing Leader Ner''onok killed (APPROX)'),
(3977, 31526, 66956, 1, '31526 A Worthy Challenge: Scarlet Monastery - High Inquisitor Whitemane killed (APPROX)'),
(3977, 32005, 66956, 1, '32005 A Worthy Challenge: Scarlet Monastery - High Inquisitor Whitemane killed (APPROX)'),
(59150, 31527, 66957, 1, '31527 A Worthy Challenge: Scarlet Halls - Flameweaver Koegler killed (APPROX)'),
(59150, 32006, 66957, 1, '32006 A Worthy Challenge: Scarlet Halls - Flameweaver Koegler killed (APPROX)'),
(59080, 31528, 66958, 1, '31528 A Worthy Challenge: Scholomance - Darkmaster Gandling killed (APPROX)'),
(59080, 32007, 66958, 1, '32007 A Worthy Challenge: Scholomance - Darkmaster Gandling killed (APPROX)'),
(61398, 31523, 66959, 1, '31523 A Worthy Challenge: Mogu''shan Palace - Xin the Weaponmaster killed (APPROX)'),
(61398, 32002, 66959, 1, '32002 A Worthy Challenge: Mogu''shan Palace - Xin the Weaponmaster killed (APPROX)');

-- 32338 The Harmonic Ointment (Operation: Shieldwall): the Ointment (92562) is in the bags of the mogu "The Blade" (61010),
-- but here The Blade was friendly (faction 35; TDB 14) with no loot. Hostile again + a quest-only drop (100% with the quest).
UPDATE `creature_template` SET `faction` = 14, `lootid` = 61010 WHERE `entry` = 61010;
DELETE FROM `creature_loot_template` WHERE `entry` = 61010 AND `item` = 92562;
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(61010, 92562, -100, '', 0, 1, 1);

-- APPROX: 13988 A Growing Problem (Northern Barrens). Retail: Tonga's Totem (46782) sends Tonga's eyes along with you and
-- 65773 credits "Tonga's Eyes Taken to Summit" (34631) on Thunderhead Summit, from a script we do not have. Here: reaching
-- Jerrik Highmountain (34626), who waits on the summit, with the quest counts.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 13988;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(34626, 25, 13988, 34631, 0, 1, '13988 A Growing Problem: reached Jerrik Highmountain on Thunderhead Summit (APPROX)');
DELETE FROM `arpg_test_spot` WHERE `name` = 'thunderhead-summit';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('thunderhead-summit', 1, -1452.0, -3283.0, 208.5, 0, 'quest pass 35: next to Jerrik Highmountain on Thunderhead Summit, 13988');
