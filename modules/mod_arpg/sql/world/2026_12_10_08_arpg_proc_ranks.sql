-- m24-exotic-crafting (owner 2026-12-10): proc rank scale, Ascended proc tiers, DoT-tick proc tuning. Idempotent.
-- Chance / damage in hundredths of a percent. kind 0 = hit procs (on-hit, spell-hit, when-struck, crushing blow), 1 = DoT-tick
-- procs, 2 = heal procs. Damage = % of max(attack power, spell power), rolled +- Arpg.Proc.DamageVariancePct.
-- Affix tiers T1-T5 use ranks 1-5 (2026_11_22_02_arpg_affix.sql), Ascended T6-T8 rank 6 (below); gems / enchants use the
-- Workbench bracket -> rank map (arpg_proc_bracket).
CREATE TABLE IF NOT EXISTS `arpg_proc_rank` (
  `kind` TINYINT UNSIGNED NOT NULL COMMENT '0 hit, 1 DoT tick, 2 heal',
  `rank` TINYINT UNSIGNED NOT NULL,
  `chance_min` INT NOT NULL, `chance_max` INT NOT NULL, `damage` INT NOT NULL,
  PRIMARY KEY (`kind`, `rank`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg proc rank windows (m24)';
REPLACE INTO `arpg_proc_rank` VALUES
(0, 1, 2000, 3000, 5000),
(1, 1, 1000, 1500, 4000),
(2, 1, 3000, 4000, 5000),
(0, 2, 3000, 4000, 7000),
(1, 2, 1500, 2000, 5600),
(2, 2, 4000, 5000, 7000),
(0, 3, 4000, 5000, 9000),
(1, 3, 2000, 2500, 7200),
(2, 3, 5000, 6000, 9000),
(0, 4, 5000, 6000, 11000),
(1, 4, 2500, 3000, 8800),
(2, 4, 6000, 7000, 11000),
(0, 5, 6000, 7000, 13000),
(1, 5, 3000, 3500, 10400),
(2, 5, 7000, 8000, 13000),
(0, 6, 7000, 8000, 15000),
(1, 6, 3500, 4000, 12000),
(2, 6, 8000, 9000, 15000);

CREATE TABLE IF NOT EXISTS `arpg_proc_bracket` (
  `bracket` TINYINT UNSIGNED NOT NULL, `rank` TINYINT UNSIGNED NOT NULL, PRIMARY KEY (`bracket`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Workbench bracket -> proc rank (m24)';
REPLACE INTO `arpg_proc_bracket` VALUES (10, 1), (20, 2), (30, 2), (40, 3), (50, 3), (60, 4), (70, 4), (80, 5), (90, 6);

-- Ascended tiers of the proc affixes = rank 6 windows (explicit rows win over "T5 x value_pct").
DELETE FROM `arpg_affix_tier` WHERE `tier` >= 6 AND `affix_id` IN (9, 10, 11, 14, 17, 66, 67, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90);
INSERT INTO `arpg_affix_tier` VALUES
(9, 6, 90, 7000, 8000),
(9, 7, 90, 7000, 8000),
(9, 8, 90, 7000, 8000),
(10, 6, 90, 7000, 8000),
(10, 7, 90, 7000, 8000),
(10, 8, 90, 7000, 8000),
(11, 6, 90, 7000, 8000),
(11, 7, 90, 7000, 8000),
(11, 8, 90, 7000, 8000),
(14, 6, 90, 7000, 8000),
(14, 7, 90, 7000, 8000),
(14, 8, 90, 7000, 8000),
(17, 6, 90, 7000, 8000),
(17, 7, 90, 7000, 8000),
(17, 8, 90, 7000, 8000),
(66, 6, 90, 7000, 8000),
(66, 7, 90, 7000, 8000),
(66, 8, 90, 7000, 8000),
(67, 6, 90, 7000, 8000),
(67, 7, 90, 7000, 8000),
(67, 8, 90, 7000, 8000),
(80, 6, 90, 8000, 9000),
(80, 7, 90, 8000, 9000),
(80, 8, 90, 8000, 9000),
(81, 6, 90, 8000, 9000),
(81, 7, 90, 8000, 9000),
(81, 8, 90, 8000, 9000),
(82, 6, 90, 8000, 9000),
(82, 7, 90, 8000, 9000),
(82, 8, 90, 8000, 9000),
(83, 6, 90, 8000, 9000),
(83, 7, 90, 8000, 9000),
(83, 8, 90, 8000, 9000),
(84, 6, 90, 8000, 9000),
(84, 7, 90, 8000, 9000),
(84, 8, 90, 8000, 9000),
(85, 6, 90, 8000, 9000),
(85, 7, 90, 8000, 9000),
(85, 8, 90, 8000, 9000),
(86, 6, 90, 8000, 9000),
(86, 7, 90, 8000, 9000),
(86, 8, 90, 8000, 9000),
(87, 6, 90, 8000, 9000),
(87, 7, 90, 8000, 9000),
(87, 8, 90, 8000, 9000),
(88, 6, 90, 3500, 4000),
(88, 7, 90, 3500, 4000),
(88, 8, 90, 3500, 4000),
(89, 6, 90, 3500, 4000),
(89, 7, 90, 3500, 4000),
(89, 8, 90, 3500, 4000),
(90, 6, 90, 3500, 4000),
(90, 7, 90, 3500, 4000),
(90, 8, 90, 3500, 4000);

-- DoT-tick procs: Withering (shadow nova at the target), Blighted (shadow chain), Contagion (the ticking DoT jumps; spell_id
-- is only the fallback when the tick has no spell). hit_pct unused since m24 (damage comes from the line).
REPLACE INTO `arpg_affix_effect` VALUES
('dot_proc_nova',   30283, 0, 8, 10, 0,    0, 32),
('dot_proc_chain',    686, 0, 10, 3, 0,    0, 32),
('dot_proc_spread',   172, 0, 10, 1, 6000, 0, 32);
