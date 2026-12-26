-- m58-terrain-layers: an even slope of about 36 degrees without creatures within 200 yd, looking uphill (test 99d).
DELETE FROM `arpg_test_spot` WHERE `name` IN ('mulgore-slope', 'barrens-slope');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('barrens-slope', 1, -3344, -1276, 245.6, 3.927, 'Even slope in the hills of the Southern Barrens, facing uphill, nothing near');
