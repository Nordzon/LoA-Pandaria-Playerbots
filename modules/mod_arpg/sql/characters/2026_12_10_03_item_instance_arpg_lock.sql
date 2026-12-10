-- m26-item-locks (owner 2026-12-10): items the player locked with the ArpgLock addon. A locked item can be equipped,
-- socketed, enchanted and imbued, but not sold, destroyed, disenchanted, salvaged, mailed, auctioned or traded.
-- Orphans (item deleted) are removed at startup. Idempotent.
CREATE TABLE IF NOT EXISTS `item_instance_arpg_lock` (
  `item_guid` INT UNSIGNED NOT NULL,
  `owner_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg locked items (m26)';
