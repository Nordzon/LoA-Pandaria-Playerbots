-- m33-superunique-drops: a level 44-48 test spot (Badlands, open ground among the Scalding Whelps, terrain z 264.6) for the
-- level 45 Superunique drop check (GM test 94). Idempotent.
DELETE FROM `arpg_test_spot` WHERE `name` IN ('badlands-digsite', 'badlands-open');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('badlands-open', 0, -6850.0, -4080.0, 265.0, 0, 'm33: Badlands open ground, area 339 (level 44-48)');
