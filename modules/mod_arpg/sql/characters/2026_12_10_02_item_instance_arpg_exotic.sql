-- m24-exotic-crafting (owner 2026-12-10): rolls of exotic gems (item in the bags), socketed exotic gems (per item + socket)
-- and exotic enchants (per item). value = chance / value in hundredths of a percent; damage = proc damage % (hundredths of
-- max(attack power, spell power)), 0 = none. Orphans (item deleted) are removed at startup. Idempotent.
CREATE TABLE IF NOT EXISTS `item_instance_arpg_gem` (
  `item_guid` INT UNSIGNED NOT NULL, `effect_idx` TINYINT UNSIGNED NOT NULL, `rank` TINYINT UNSIGNED NOT NULL,
  `value` INT NOT NULL, `damage` INT NOT NULL DEFAULT 0,
  PRIMARY KEY (`item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg exotic gem rolls (m24)';
CREATE TABLE IF NOT EXISTS `item_instance_arpg_socket` (
  `item_guid` INT UNSIGNED NOT NULL, `socket` TINYINT UNSIGNED NOT NULL COMMENT '0-2 = SOCK_ENCHANTMENT_SLOT + socket',
  `effect_idx` TINYINT UNSIGNED NOT NULL, `rank` TINYINT UNSIGNED NOT NULL, `value` INT NOT NULL, `damage` INT NOT NULL DEFAULT 0,
  PRIMARY KEY (`item_guid`, `socket`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg socketed exotic gems (m24)';
CREATE TABLE IF NOT EXISTS `item_instance_arpg_enchant` (
  `item_guid` INT UNSIGNED NOT NULL, `effect_idx` TINYINT UNSIGNED NOT NULL, `rank` TINYINT UNSIGNED NOT NULL,
  `value` INT NOT NULL, `damage` INT NOT NULL DEFAULT 0,
  PRIMARY KEY (`item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg exotic enchants (m24)';
