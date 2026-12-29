-- Quest pass 57 (owner 2026-12-29): 9821 Eating Damnation wants 10 Enraged Crusher Cores, but only 2 Enraged Crushers (18062) stood in
-- the area its map marks (Nagrand's eastern hills). TrinityCore's TDB has 9 there; these are the 7 we lacked. Idempotent.
DELETE FROM `creature` WHERE `guid` BETWEEN 9200244 AND 9200250;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
  `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200244, 18062, 530, 3518, 3518, 1, 1, -630.111, 7560.03, 107.824, 2.90133, 20, 5, 1),
(9200245, 18062, 530, 3518, 3518, 1, 1, -671.551, 7435.94, 74.1448, 5.8729, 20, 5, 1),
(9200246, 18062, 530, 3518, 3518, 1, 1, -749.442, 7310.29, 51.7866, 3.42593, 20, 5, 1),
(9200247, 18062, 530, 3518, 3518, 1, 1, -683.573, 7239.2, 61.6943, 2.85631, 20, 5, 1),
(9200248, 18062, 530, 3518, 3518, 1, 1, -681.09, 7230.54, 61.9811, 6.24812, 20, 5, 1),
(9200249, 18062, 530, 3518, 3518, 1, 1, -623.451, 7158.26, 63.2681, 0.365027, 20, 5, 1),
(9200250, 18062, 530, 3518, 3518, 1, 1, -587.671, 7148.41, 67.7279, 3.9106, 20, 5, 1);
