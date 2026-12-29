-- mod_arpg m70-quest-essence: which freely repeatable quests already paid essence (until the daily reset in `expires`), and the
-- one-time back pay for quests done before m70 (quest = 0, `expires` = essences paid). Idempotent.
CREATE TABLE IF NOT EXISTS `character_arpg_quest_essence` (
  `guid`    INT UNSIGNED NOT NULL,
  `quest`   INT UNSIGNED NOT NULL COMMENT '0 = the back pay is settled',
  `expires` BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time of the daily reset; back pay row: essences paid',
  PRIMARY KEY (`guid`, `quest`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg quest essence bookkeeping';
