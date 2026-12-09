-- q4-pandaria-quests: quest credit that never arrived (docs/PANDARIA-QUEST-AUDIT.md). Idempotent.
--
-- 1. Dummy quest spells: the quest item (or clickable object) casts a dummy spell on its proper target (conditions keep the
--    target right), but nothing turned the cast into kill credit. spell_arpg_quest_credit (World/QuestCredit.cpp) reads this table.
CREATE TABLE IF NOT EXISTS `arpg_quest_spell_credit` (
  `spell_id` INT UNSIGNED NOT NULL,
  `credit_entry` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'kill credit (quest objective creature) given to the caster',
  `cast_spell` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'optional spell the caster then casts on himself (triggered)',
  `comment` VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `arpg_quest_spell_credit` WHERE `spell_id` IN (121527, 110455, 139603, 139736);
INSERT INTO `arpg_quest_spell_credit` (`spell_id`, `credit_entry`, `cast_spell`, `comment`) VALUES
(121527, 62357, 0, '31004 Preserved in Amber: Klaxxi Tuning Fork on the Ancient Amber Chunk (object 212868)'),
(110455, 58351, 0, '30156 Feeding Time: Saltback Meat thrown to a hatchling'),
(139603, 70272, 0, '32637 Overpowered: Kirin Tor Mana Crystal on a Sunreaver Mana Collector (object 216299)'),
(139736, 70273, 0, '32305 Overpowered: Sunreaver Mana Crystal on a Kirin Tor Mana Focus (object 216316)');

DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_quest_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spell_id`, 'spell_arpg_quest_credit' FROM `arpg_quest_spell_credit`;

-- 2. 29932 The Temple of the Jade Serpent: "Elder Sage Wind-Yi spoken to" (credit 57290). Talking to Wind-Yi (57242) gives it;
--    the credit only counts while the quest is open.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 57242 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 57242 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`,
  `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`,
  `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(57242, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 0, 33, 57290, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0,
 'Elder Sage Wind-Yi - On Gossip Hello - Quest Credit 57290 (29932 The Temple of the Jade Serpent)');

-- 3. 30797 It Was Almost Alive (Kun-Lai; first of Lorewalker Cho's Thunder King chain 30797 > 30799 > 30798 > 30800 > ...): its quest
--    giver, the open book "Curious Text" 211754, was never spawned. The Torn Page chest (211780) and the book's visual (211783) stand
--    in the Tomb of Conquerors' antechamber, so the book goes on the same spot. Our gameobject guids: 9300001+.
DELETE FROM `gameobject` WHERE `guid` = 9300001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
  `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT 9300001, 211754, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
  `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, 120, 255, 1 FROM `gameobject` WHERE `guid` = 542705;
