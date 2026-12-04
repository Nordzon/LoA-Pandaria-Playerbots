-- Owner play spots (2026-12-04): flight masters where the owner's characters were set up for Vow testing. game_tele
-- "SplintertreePost" is under the terrain, so these use the flight masters' own positions. Idempotent.
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('splintertree-fm', 1, 2302.5, -2522.0, 104.5, 0.4, 'Splintertree Post flight master, Ashenvale (Horde, level 20)'),
('darkshire-fm', 0, -10512.0, -1262.5, 41.5, 4.36, 'Darkshire flight master, Duskwood (Alliance, level 20)');
