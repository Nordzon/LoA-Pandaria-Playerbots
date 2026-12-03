-- mod_arpg m17-vows: the Vows a character swore (slot 0 from level 20, slot 1 from level 80). Idempotent.
CREATE TABLE IF NOT EXISTS `character_arpg_vow` (
  `guid` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `vow` INT UNSIGNED NOT NULL,
  `switched_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,   -- unix time of the last change in this slot
  PRIMARY KEY (`guid`, `slot`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
