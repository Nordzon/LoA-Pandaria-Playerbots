-- mod_arpg m39-difficulty-rewards: the dungeon slider (separate from the open-world difficulty; owner 2026-12-17). Idempotent.
SET @have := (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
              AND table_name = 'character_arpg_difficulty' AND column_name = 'dungeon');
SET @sql := IF(@have = 0,
  'ALTER TABLE `character_arpg_difficulty` ADD COLUMN `dungeon` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''dungeon slider 0-5'' AFTER `tier`',
  'SELECT 1');
PREPARE arpg_stmt FROM @sql;
EXECUTE arpg_stmt;
DEALLOCATE PREPARE arpg_stmt;
