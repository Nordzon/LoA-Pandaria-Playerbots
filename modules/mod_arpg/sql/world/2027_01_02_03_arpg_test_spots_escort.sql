-- m84-escort-pace: test spots next to two escort robots (GM test 84c). Idempotent.
DELETE FROM `arpg_test_spot` WHERE `name` IN ('escort-oox17', 'escort-oox09');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('escort-oox17', 1, -8850.0, -4374.0, 45.2, 3.0, 'm84: Homing Robot OOX-17/TN 7784, quest 648 (Tanaris)'),
('escort-oox09', 0, 501.5, -3474.0, 117.2, 3.9, 'm84: Homing Robot OOX-09/HL 7806, quest 836 (Hinterlands)');
-- on its path, 92 yd from the start: a robot (or its corpse) left there by an earlier run only updates with a player near
DELETE FROM `arpg_test_spot` WHERE `name` = 'escort-oox17-path';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('escort-oox17-path', 1, -8758.02, -4366.38, 25, 3, 'm84: on the path of OOX-17');
