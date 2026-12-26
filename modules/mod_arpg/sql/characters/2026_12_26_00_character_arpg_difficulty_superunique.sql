-- mod_arpg m57-superunique-health: the Superunique health slider in steps (0 = 100 %). Idempotent.
SET @have := (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
              AND table_name = 'character_arpg_difficulty' AND column_name = 'superunique');
SET @sql := IF(@have = 0,
  'ALTER TABLE `character_arpg_difficulty` ADD COLUMN `superunique` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Superunique health slider, steps'' AFTER `dungeon`',
  'SELECT 1');
PREPARE arpg_stmt FROM @sql;
EXECUTE arpg_stmt;
DEALLOCATE PREPARE arpg_stmt;
