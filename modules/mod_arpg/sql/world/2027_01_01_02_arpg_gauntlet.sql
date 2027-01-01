-- m83-gauntlet (owner 2027-01-01): where the opponents of the Gauntlet (an emptied Ragefire Chasm, map 389) appear, in fighting
-- order from the entrance to the last chamber. The number of rows = the number of opponents of a run. All of them are spots where
-- the dungeon's own monsters stand, at least 55 yards apart.
CREATE TABLE IF NOT EXISTS `arpg_gauntlet_spot` (
  `step` TINYINT UNSIGNED NOT NULL PRIMARY KEY,
  `x` FLOAT NOT NULL, `y` FLOAT NOT NULL, `z` FLOAT NOT NULL, `o` FLOAT NOT NULL DEFAULT 0,
  `comment` VARCHAR(100) NOT NULL DEFAULT ''
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg m83: opponents of the Gauntlet';
DELETE FROM `arpg_gauntlet_spot`;
INSERT INTO `arpg_gauntlet_spot` (`step`, `x`, `y`, `z`, `o`, `comment`) VALUES
(1,  -75.0,  -35.0, -19.0, 0.2, 'first tunnel'),
(2, -150.5,  -32.0, -36.0, 0.0, 'descent'),
(3, -215.5,  -37.0, -53.5, 0.1, 'lower tunnel'),
(4, -275.0,  -50.0, -60.7, 0.4, 'Adarogg''s cave'),
(5, -286.8,    9.5, -46.2, 5.0, 'ramp up'),
(6, -195.7,    6.8, -34.5, 3.1, 'upper tunnel'),
(7, -117.0,   71.0, -20.7, 5.3, 'Koranthal''s cave'),
(8, -204.7,   92.8, -25.4, 5.9, 'towards the lava lake'),
(9, -295.5,  147.0, -25.0, 5.3, 'west shore of the lava lake'),
(10, -360.5, 198.2, -22.4, 0.6, 'Gordoth''s chamber');
DELETE FROM `arpg_test_spot` WHERE `name` = 'ragefire-inside';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('ragefire-inside', 389, 0.8, -8.2, -15.5, 4.71, 'm83: Ragefire Chasm entrance (stock monsters without a Gauntlet, 61b)');
