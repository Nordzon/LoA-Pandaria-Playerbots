-- Demonic Siphon tuning (m20b-warlock-tank, owner 2026-12-06: "we might tune along the way, export these values in the DB").
-- Read at startup and by .arpg reload; a row here wins over the arpg.conf Arpg.Warlock.Siphon* value. Idempotent.
CREATE TABLE IF NOT EXISTS `arpg_warlock_siphon` (
  `name`    VARCHAR(32) NOT NULL,
  `value`   FLOAT       NOT NULL,
  `comment` VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Demonic Siphon (Drain Life in Dark Apotheosis) numbers';
REPLACE INTO `arpg_warlock_siphon` (`name`, `value`, `comment`) VALUES
('fury_cost',          30,   'Demonic Fury spent per Siphon'),
('range',              8,    'yd around the warlock'),
('spell_power_pct',    60,   'per enemy: base_per_level x level + this % of spell power (then damage-done bonuses, can crit)'),
('base_per_level',     8,    'per enemy, x character level'),
('heal_pct',           30,   'the warlock heals this % of all damage dealt'),
('cooldown_ms',        1500, 'between Siphons'),
('harvest_damage_pct', 25,   'Harvest Life talent (108371): +% Siphon damage'),
('harvest_heal_pct',   25,   'Harvest Life talent (108371): +% Siphon healing'),
('can_crit',           1,    '1 = Siphon hits roll for a spell crit'),
('done_bonuses',       1,    '1 = Siphon damage gets the warlock''s damage-done bonuses (auras, talents, affixes)');
