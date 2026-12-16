-- mod_arpg m35-difficulty: each character's personal difficulty, Champion mode and monster tier. Idempotent.
CREATE TABLE IF NOT EXISTS `character_arpg_difficulty` (
  `guid` INT UNSIGNED NOT NULL,
  `difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 0,   -- levels added to the monsters near this character (0-5)
  `champions` TINYINT UNSIGNED NOT NULL DEFAULT 0,    -- 0 normal, 1 fewer, 2 duel
  `tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,         -- monster tier at the max level
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
