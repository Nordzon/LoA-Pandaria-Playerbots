-- m82: an open-air dungeon for the "flying mounts stay blocked in dungeon combat" test (35b).
DELETE FROM `arpg_test_spot` WHERE `name` = 'zulfarrak-inside';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('zulfarrak-inside', 209, 1212.67, 842.04, 8.93, 0, 'm82: Zul''Farrak entrance (open-air dungeon, map 209)');
