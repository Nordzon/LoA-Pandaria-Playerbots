-- m84-escort-pace: test spots next to two escort robots (GM test 84c). Idempotent.
DELETE FROM `arpg_test_spot` WHERE `name` IN ('escort-oox17', 'escort-oox09');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('escort-oox17', 1, -8850.0, -4374.0, 45.2, 3.0, 'm84: Homing Robot OOX-17/TN 7784, quest 648 (Tanaris)'),
('escort-oox09', 0, 501.5, -3474.0, 117.2, 3.9, 'm84: Homing Robot OOX-09/HL 7806, quest 836 (Hinterlands)');
