-- m61-dry-superuniques: Zangarmarsh, where many rares live in the water (test 69b).
DELETE FROM `arpg_test_spot` WHERE `name` = 'zangar-marsh';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('zangar-marsh', 530, -529.8, 6443.2, 24.4, 4.79, 'A Bog Lurker spawn point in Zangarmarsh, water around');
