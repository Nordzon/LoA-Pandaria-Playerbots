-- ARPG quest fixes, pass 44 (2026-12-16, unattended run). Idempotent.

-- 32372 De-Subjugation (Horde, Echo Isles, Thrall): follow-up of The Horde Is Family (pass 43 made Thrall start that one), but
--    nobody offered it. TDB + Wowhead: Thrall 68025 gives and takes it. Pass 19 spawned its Kor'kron Overseers / Subjugators;
--    Gul'tar the Subjugator 68048 (kill 1) was spawned nowhere: spawned at his Wowhead pin, which is exactly on our pass 19
--    Overseer spot 9200158 (same z).
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (68025, 32372);
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES (68025, 32372);
DELETE FROM `creature` WHERE `guid` = 9200217;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200217, 68048, 1, 6453, 4866, 1, 1, -1319.75, -5604.32, 20.74, 0, 120, 0, 0);  -- 32372 De-Subjugation: Gul'tar the Subjugator
