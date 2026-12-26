-- m53-bigger-ground-shapes (owner 2026-12-26): the board, the looping legs and the small impacts reach further than a player can
-- run during the cast (35 yd in 5 s; the small skill: 60 % of the size, 17.5 yd in 2.5 s), so a safe spot inside has to be found.
-- cones = the small cone on six sides (Arpg.Mechanic.SixCones). Idempotent; runs after 2026_11_30_03, which sets the old sizes.
UPDATE `arpg_mechanic_shape` SET `size` = 78 WHERE `name` = 'checkers';   -- 13 x 13 squares of 6 yd
UPDATE `arpg_mechanic_shape` SET `size` = 60 WHERE `name` = 'spiral';     -- 4 legs of 30 yd
UPDATE `arpg_mechanic_shape` SET `size` = 72 WHERE `name` = 'meteors';    -- 37 circles of 3.6 yd radius
REPLACE INTO `arpg_mechanic_shape` (`name`, `size`, `enabled`, `cast_ms`) VALUES ('cones', 30, 1, 5000);
-- the cross twice, 45 degrees apart (Arpg.Mechanic.DoubleCross); size as the cross
REPLACE INTO `arpg_mechanic_shape` (`name`, `size`, `enabled`, `cast_ms`) VALUES ('doublex', 30, 1, 5000);
