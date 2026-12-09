-- mod_arpg q5-sunsong-farm: one row per plot a character has touched at Sunsong Ranch (no row = untilled). Idempotent.
CREATE TABLE IF NOT EXISTS `character_arpg_farm_plot` (
  `guid` INT UNSIGNED NOT NULL,
  `plot` TINYINT UNSIGNED NOT NULL,                   -- 0-15 = world.arpg_farm_plot_pos.plot
  `state` TINYINT UNSIGNED NOT NULL DEFAULT 0,        -- Arpg::Core::PlotState
  `crop` TINYINT UNSIGNED NOT NULL DEFAULT 0,         -- world.arpg_farm_crop.crop_id, 0 = none
  `planted_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,    -- unix time
  PRIMARY KEY (`guid`, `plot`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
