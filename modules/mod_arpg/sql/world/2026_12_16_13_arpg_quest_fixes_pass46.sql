-- ARPG quest fixes, pass 46 (2026-12-16, unattended run). Idempotent.

-- Ruins of Ogudei dailies (Krasarang, area 6369): 32346 Oi Ain't Afraid o' No Ghosts! (A, kill 12 Spiritbound Mogu), 32347 Eviction
--    Notice (A, kill any 10 Reliquary), 32115 Shackles of the Past (A) / 32345 We're Not Monsters! (H) (free 14 Troubled Slave
--    Spirits). None of the targets was spawned (our DB, TDB). Wowhead has one pin per NPC: the three Reliquary types share
--    (-691.7, -933.3), Brutalizer (-691.7, -989.6), Arcanist (-610.4, -1008.3), Slave Spirit (-635.4, -961.5, on a ledge).
--    APPROX: six of each group around its pin (z = terrain measured under each spot with `.arpg test height`), 30 s respawn;
--    Arcanist / Mage / Commander / Scout already carry KillCredit1 to the objective. Retail frees the spirits with an interaction
--    (unknown); here killing a spirit (neutral, attackable) counts as freeing it. phaseMask 7: area 6369 grants phases 2 and 4.
DELETE FROM `creature` WHERE `guid` BETWEEN 9200220 AND 9200243;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200220, 68126, 870, 6134, 6369, 1, 7, -691.67, -933.33, 21.15, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Blood Knight
(9200221, 68126, 870, 6134, 6369, 1, 7, -685.67, -929.33, 23.13, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Blood Knight
(9200222, 68114, 870, 6134, 6369, 1, 7, -697.67, -929.33, 20.16, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Mage
(9200223, 68114, 870, 6134, 6369, 1, 7, -686.67, -938.33, 22.73, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Mage
(9200224, 68308, 870, 6134, 6369, 1, 7, -696.67, -938.33, 22.63, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Commander
(9200225, 67861, 870, 6134, 6369, 1, 7, -691.67, -925.33, 19.75, 0, 30, 0, 0),  -- 32347 Eviction Notice: Reliquary Scout
(9200226, 68073, 870, 6134, 6369, 1, 7, -691.67, -989.58, 34.11, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200227, 68073, 870, 6134, 6369, 1, 7, -685.67, -985.58, 33.49, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200228, 68073, 870, 6134, 6369, 1, 7, -697.67, -985.58, 33.83, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200229, 68073, 870, 6134, 6369, 1, 7, -686.67, -994.58, 34.12, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200230, 68073, 870, 6134, 6369, 1, 7, -696.67, -994.58, 34.50, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200231, 68073, 870, 6134, 6369, 1, 7, -691.67, -981.58, 33.18, 0, 30, 0, 0),  -- 32346: Spiritbound Brutalizer
(9200232, 68070, 870, 6134, 6369, 1, 7, -610.42, -1008.33, 69.43, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200233, 68070, 870, 6134, 6369, 1, 7, -604.42, -1004.33, 71.25, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200234, 68070, 870, 6134, 6369, 1, 7, -616.42, -1004.33, 65.08, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200235, 68070, 870, 6134, 6369, 1, 7, -605.42, -1013.33, 70.79, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200236, 68070, 870, 6134, 6369, 1, 7, -615.42, -1013.33, 65.39, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200237, 68070, 870, 6134, 6369, 1, 7, -610.42, -1000.33, 70.85, 0, 30, 0, 0),  -- 32346: Spiritbound Arcanist (credit 68073)
(9200238, 68074, 870, 6134, 6369, 1, 7, -635.42, -961.46, 73.19, 0, 30, 0, 0),  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
(9200239, 68074, 870, 6134, 6369, 1, 7, -629.42, -957.46, 73.52, 0, 30, 0, 0),  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
(9200240, 68074, 870, 6134, 6369, 1, 7, -641.42, -957.46, 73.64, 0, 30, 0, 0),  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
(9200241, 68074, 870, 6134, 6369, 1, 7, -630.42, -966.46, 70.97, 0, 30, 0, 0),  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
(9200242, 68074, 870, 6134, 6369, 1, 7, -640.42, -966.46, 67.82, 0, 30, 0, 0),  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
(9200243, 68074, 870, 6134, 6369, 1, 7, -635.42, -953.46, 74.85, 0, 30, 0, 0);  -- 32115 / 32345: Troubled Slave Spirit (APPROX: kill = release)
