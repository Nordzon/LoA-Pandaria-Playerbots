-- m24-exotic-crafting (owner 2026-12-10): proc lines roll a damage % too (hundredths of max(attack power, spell power)).
-- 0 = not a proc line, or a line from before m24 (the world server rolls one at startup, see AffixRoller MigrateProcLines).
-- Idempotent.
SET @col := (SELECT COUNT(*) FROM information_schema.COLUMNS
             WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_arpg_affix' AND COLUMN_NAME = 'value2');
SET @sql := IF(@col = 0,
    'ALTER TABLE `item_instance_arpg_affix` ADD COLUMN `value2` INT NOT NULL DEFAULT 0 COMMENT ''m24: proc damage % (hundredths), 0 = none'' AFTER `value`',
    'SELECT 1');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
