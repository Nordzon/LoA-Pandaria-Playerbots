-- m72-starburst (owner 2026-12-29): a Superunique's big cone becomes six cones with a blast in the middle, in two waves. size = the
-- shortest cones (reach 1.15 x size = 34 yd); they always reach Arpg.Mechanic.StarburstPast yd beyond the target. Idempotent.
REPLACE INTO `arpg_mechanic_shape` (`name`, `size`, `enabled`, `cast_ms`) VALUES ('starburst', 30, 1, 5000);
-- Crossfire (owner 2026-12-30) instead of the lane: beams 46 yd long, 9 yd wide, 6 yd of safe ground between them.
REPLACE INTO `arpg_mechanic_shape` (`name`, `size`, `enabled`, `cast_ms`) VALUES ('beams', 45, 1, 5000), ('grid', 45, 1, 5000);
