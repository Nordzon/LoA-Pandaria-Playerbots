-- m83-gauntlet: where a character inside the Gauntlet came from, and its finished runs. Idempotent.
CREATE TABLE IF NOT EXISTS `character_arpg_gauntlet` (
  `guid`   INT UNSIGNED NOT NULL PRIMARY KEY,
  `active` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = inside, goes back to this position',
  `map`    INT UNSIGNED NOT NULL DEFAULT 0,
  `x` FLOAT NOT NULL DEFAULT 0, `y` FLOAT NOT NULL DEFAULT 0, `z` FLOAT NOT NULL DEFAULT 0, `o` FLOAT NOT NULL DEFAULT 0,
  `runs`   INT UNSIGNED NOT NULL DEFAULT 0,
  `best_s` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'fastest run in seconds'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg m83: the Gauntlet';
