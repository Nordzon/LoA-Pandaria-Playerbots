-- 28598 Aiming High (Twilight Highlands), owner 2026-12-18: use upstream's real cannon scene (npc_fargo_flintlocke fires
-- you onto the Skyshredder, plant Flintlocke's Explosives below deck; upstream 2026_12_15_08_world_aiming_high) instead of
-- our pass 11 APPROX (talking to Fargo gave both credits). Runs after pass 11, which re-inserts its rows on every apply.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 49020 AND `source_type` = 0 AND `id` IN (0, 1);
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_fargo_flintlocke' WHERE `entry` = 49020;
