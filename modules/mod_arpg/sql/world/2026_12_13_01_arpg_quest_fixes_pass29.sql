-- Quest pass 29 (owner 2026-12-13, Badlands): 27889 New Kargath - "Bring the Purified Black Dragon Egg to Rhea at New
-- Kargath". Rhea (46654) had only her first spot (Lethlor Ravine side, -6989 -3941); the chain moves her to New Kargath
-- (Wowhead pin -6721.6 -2454.8; z from the inn floor spawns around her, 272.8). Second spawn at New Kargath, a copy of
-- the first (same entry, model, health). Hand guid range 9200100-199. Idempotent.
DELETE FROM `creature` WHERE `guid` = 9200199;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `phaseId`, `phaseGroup`, `modelid`,
  `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawntimesecs_max`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `unit_flags2`, `dynamicflags`,
  `ScriptName`, `walk_mode`, `VerifiedBuild`)
SELECT 9200199, `id`, `map`, 3, 5565, `spawnMask`, `phaseMask`, `phaseId`, `phaseGroup`, `modelid`, `equipment_id`,
  -6721.6, -2454.8, 272.8, 4.7, `spawntimesecs`, `spawntimesecs_max`, 0, 0, `curhealth`, `curmana`, 0, `npcflag`, `npcflag2`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `ScriptName`, `walk_mode`, 0
FROM `creature` WHERE `guid` = 161536;
