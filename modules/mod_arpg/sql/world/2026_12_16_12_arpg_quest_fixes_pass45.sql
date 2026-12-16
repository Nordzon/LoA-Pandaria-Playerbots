-- ARPG quest fixes, pass 45 (2026-12-16, unattended run). Idempotent.

-- 32127 All Dead, All Dead (Horde, Krasarang, Domination Point): kill Captain Mulkey 67627 and Captain Brent the Black 67626 on
--    the Alliance ships off the southern shore. Neither was spawned. Mulkey: Wowhead pin 7 yd from the Bomb Wagon 546049, which
--    stands on a ship deck at z 0.2 (terrain below is -14: the deck is not in the height map). Brent: his Wowhead pins are on a
--    second ship 120 yd north with no spawn of anything within 40 yd, so the deck height is unknown.
--    APPROX: Brent stands on Mulkey's deck, between the two Bomb Wagons. phaseMask 7: area 6371 is phased (Landfall, pass 40).
DELETE FROM `creature` WHERE `guid` IN (9200218, 9200219);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200218, 67627, 870, 6134, 6371, 1, 7, -2497.92, 2244.79, 0.20, 0, 120, 0, 0),  -- 32127: Captain Mulkey (Wowhead pin)
(9200219, 67626, 870, 6134, 6371, 1, 7, -2502.40, 2248.30, 0.20, 0, 120, 0, 0);  -- 32127: Captain Brent the Black (APPROX: Mulkey's deck)
