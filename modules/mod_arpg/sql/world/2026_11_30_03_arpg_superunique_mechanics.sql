-- Superunique ground mechanics + skill pool (change m13-superunique-mechanics, owner 2026-11-30, shapes reviewed live).
-- Idempotent.

CREATE TABLE IF NOT EXISTS `arpg_mechanic_shape` (
  `name`    VARCHAR(16)      NOT NULL COMMENT 'Core/GroundShapes name',
  `size`    FLOAT            NOT NULL COMMENT 'yd: width / length / outer radius (see GroundShapes.h); cone length follows the distance',
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `cast_ms` INT UNSIGNED     NOT NULL DEFAULT 5000 COMMENT 'cast bar / countdown; 0 = Arpg.Mechanic.CastMs',
  PRIMARY KEY (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Superunique ground mechanic shapes (two per Superunique, by id)';

-- cast_ms came after the first version: add it to an existing table (idempotent).
SET @arpg_c := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'arpg_mechanic_shape' AND COLUMN_NAME = 'cast_ms');
SET @arpg_s := IF(@arpg_c = 0, 'ALTER TABLE `arpg_mechanic_shape` ADD COLUMN `cast_ms` INT UNSIGNED NOT NULL DEFAULT 5000', 'SELECT 1');
PREPARE arpg_st FROM @arpg_s;
EXECUTE arpg_st;
DEALLOCATE PREPARE arpg_st;

-- cast_ms = how long the player has to react (cast bar + countdown); 0 = Arpg.Mechanic.CastMs. Owner may lower it.
REPLACE INTO `arpg_mechanic_shape` (`name`, `size`, `enabled`, `cast_ms`) VALUES
('circle',   16, 1, 5000),
('cone',     20, 1, 5000),
('square',   20, 1, 5000),
('triangle', 20, 1, 5000),
('nova',     18, 1, 5000),   -- centre circle radius ~4 + rings at ~8 / ~16 (owner pick)
('checkers', 25, 1, 5000),
('x',        30, 1, 5000),
('spiral',   30, 1, 5000),
('lane',     30, 1, 5000),
('halfmoon', 24, 1, 5000),
('meteors',  32, 1, 5000);

CREATE TABLE IF NOT EXISTS `arpg_superunique_skill` (
  `spell_id`         INT UNSIGNED     NOT NULL,
  `kind`             TINYINT UNSIGNED NOT NULL COMMENT '0 instant, 1 cast (interruptible), 2 must-interrupt',
  `every_ms`         INT UNSIGNED     NOT NULL,
  `damage_pct`       SMALLINT UNSIGNED NOT NULL COMMENT 'x the band affix damage (% of max health)',
  `min_player_level` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `stun`             TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = the 5th skill from Arpg.Mechanic.StunLevel (stuns <= 2 s)',
  PRIMARY KEY (`spell_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Superunique skill pool: two targeted skills per Superunique (by id)';

DELETE FROM `arpg_superunique_skill`;
INSERT INTO `arpg_superunique_skill` (`spell_id`, `kind`, `every_ms`, `damage_pct`, `min_player_level`, `stun`) VALUES
-- instants
(845,   0,  6000,  50,  1, 0),   -- Cleave
(6343,  0, 10000,  60,  1, 0),   -- Thunder Clap
(2136,  0,  9000,  50,  1, 0),   -- Fire Blast
(8042,  0,  9000,  55,  5, 0),   -- Earth Shock
(120,   0, 12000,  50, 10, 0),   -- Cone of Cold
(30455, 0,  8000,  50, 10, 0),   -- Ice Lance
-- casts (interruptible)
(133,   1,  8000,  70,  1, 0),   -- Fireball
(116,   1, 12000,  80,  1, 0),   -- Frostbolt
(585,   1,  9000,  60,  1, 0),   -- Smite
(13748, 1,  8000,  60,  5, 0),   -- Arcane Bolt
(8092,  1, 10000,  70, 10, 0),   -- Mind Blast
(15797, 1, 12000,  70, 15, 0),   -- Lightning Breath
(421,   1, 14000,  70, 20, 0),   -- Chain Lightning
-- must-interrupt (big)
(686,   2, 20000, 160, 35, 0),   -- Shadow Bolt
(403,   2, 20000, 160, 35, 0),   -- Lightning Bolt
(12466, 2, 20000, 160, 35, 0),   -- Fireball (3 s)
-- stuns (<= 2 s), the 5th skill from player level 60
(20549, 0, 18000,   0, 60, 1),   -- War Stomp (2 s, around the Superunique)
(17308, 0, 18000,   0, 60, 1),   -- Stun (2 s)
(22592, 0, 18000,   0, 60, 1),   -- Knockdown (2 s)
(12734, 0, 18000,  30, 60, 1);   -- Ground Smash (2 s, frontal)

-- Carrier casts of the ground mechanics: AfterCast tells the mechanic the cast was not interrupted.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_mechanic_carrier';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(24995, 'spell_arpg_mechanic_carrier'),   -- "Pyroblast" (dummy, interruptible)
(25150, 'spell_arpg_mechanic_carrier');   -- "Molten Rain" (dummy, not interruptible)
