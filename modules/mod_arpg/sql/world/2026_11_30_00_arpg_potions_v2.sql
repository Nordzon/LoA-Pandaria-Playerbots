-- mod_arpg: potions v2 (owner 2026-11-30). Idempotent.
--   Three kinds share the 10 s cooldown: Health 25%, Mana 25%, Rejuvenation 20% of both. One item per kind drops (tier 1);
--   the other potion items stay usable at the same values (tier 0: never picked for a drop).
--   New: Regeneration (Restorative Potion 9030) - out of combat only, 100% health and mana over 15 s, own (no) cooldown,
--   "to reduce downtime for DPS". mod_arpg Loot/Potions, kind 3.
UPDATE `arpg_potion` SET `pct` = 25, `tier` = 0 WHERE `kind` IN (0, 1);
UPDATE `arpg_potion` SET `pct` = 20, `tier` = 0 WHERE `kind` = 2;
UPDATE `arpg_potion` SET `tier` = 1 WHERE `item_id` IN (929, 3827, 18253);   -- Healing Potion, Mana Potion, Major Rejuvenation
REPLACE INTO `arpg_potion` VALUES (9030, 3, 1, 100);                         -- Restorative Potion = Regeneration

-- Drops: one more weight, the Regeneration potion (the table is recreated with the column).
DROP TABLE IF EXISTS `arpg_potion_drop`;
CREATE TABLE `arpg_potion_drop` (
  `source`     TINYINT UNSIGNED NOT NULL,
  `tier`       TINYINT UNSIGNED NOT NULL,
  `chance_pct` FLOAT NOT NULL,
  `w_heal`     SMALLINT UNSIGNED NOT NULL,
  `w_mana`     SMALLINT UNSIGNED NOT NULL,
  `w_rejuv`    SMALLINT UNSIGNED NOT NULL,
  `w_regen`    SMALLINT UNSIGNED NOT NULL,
  PRIMARY KEY (`source`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg potion drops by monster kind (0 normal, 1 elite, 2 Champion, 3 Superunique, 4 boss)';
INSERT INTO `arpg_potion_drop` VALUES
(0, 1,   5, 45, 25, 10, 20),
(1, 2,  15, 45, 25, 10, 20),
(2, 3,  50, 40, 25, 15, 20),
(3, 5, 100, 35, 25, 20, 20),
(4, 6, 100, 35, 25, 20, 20);

-- The Regeneration potion: 999 stacks, any level, NOT the shared potion category / cooldown.
UPDATE `item_template` SET `stackable` = 999, `RequiredLevel` = 1, `spellcooldown_1` = 0, `spellcategory_1` = 0,
       `spellcategorycooldown_1` = 0, `RequiredSkill` = 0, `RequiredSkillRank` = 0
WHERE `entry` = 9030;
DELETE FROM `hotfix_data` WHERE `type` = 2442913102 AND `entry` = 9030;
INSERT INTO `hotfix_data` (`entry`, `type`, `hotfixDate`) VALUES (9030, 2442913102, '2026-11-30 10:00:00');
DELETE FROM `item_script_names` WHERE `Id` = 9030;
INSERT INTO `item_script_names` (`Id`, `ScriptName`) VALUES (9030, 'arpg_potion');
