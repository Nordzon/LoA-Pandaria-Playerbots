-- Owner 2026-12-02 (Stonetalon, Seek and Destroy): Gnome Wing Commanders (42017) "out of range" while standing next to them.
-- They are the pilots of the Gnomish Bomber (42015, vehicle_template_accessory seats them at runtime); the 17 static spawns
-- left after upstream's loose-riders pass (sql/updates/world/2026_10_29_1007b) hang in mid-air without a bomber: the client
-- draws them on the ground, the server keeps them ~40 yd up. Remove the static ones (the bombers keep their own pilots).
-- Idempotent. Undo: restore from a world backup.
DELETE FROM `creature_addon` WHERE `guid` IN (SELECT `guid` FROM (SELECT `guid` FROM `creature` WHERE `id` = 42017) AS t);
DELETE FROM `creature` WHERE `id` = 42017;
