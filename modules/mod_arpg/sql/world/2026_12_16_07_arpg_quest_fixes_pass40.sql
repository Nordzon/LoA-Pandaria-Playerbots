-- Quest pass 40 (2026-12-16): "not offered" quests whose Wowhead giver / hand-in is spawned here but not linked
-- (wowhead_quests.py over the 449 not-offered quests of all audit reports: 151 cut, 298 live, these have our NPC).
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES
(56063, 31541), (56063, 31544),   -- Inkmaster Jo Po: Set in Jade, A Tribute to the Dead (Inscription dailies)
(56064, 31542),                   -- Inkmaster Glenzu: Incarnadine Ink
(63070, 31553), (63070, 31826),   -- Valeena: On The Mend, Level Up! (battle-pet tutorial)
(63077, 31568),                   -- Lehna: On The Mend
(63083, 31582),                   -- Will Larsons: Learning the Ropes
(63080, 31824),                   -- Jarson Everlong: Level Up!
(67386, 32146), (67386, 32157),   -- Sky Admiral Rogers: Hammer to Fall, The Only Good Goblin... (Lion's Landing dailies)
(68077, 32327), (68077, 32328);   -- Fanlyr Silverthorn (Darnassus, pass 38): The Darnassus Mission, Victorious Return
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(56063, 31541), (56063, 31544), (56064, 31542),
(63070, 31553), (63070, 31826), (63077, 31568), (63083, 31582), (63080, 31824),
(67386, 32146), (67386, 32157),
(68077, 32327);
-- quest-giver flag for any of them that lacks it
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (56063, 56064, 63070, 63077, 63083, 63080, 67386, 68077);

-- Battle-pet trainers Wowhead lists as giver / hand-in of the tutorial copies (Learning the Ropes / On The Mend / Got one! ...)
-- for their race, spawned nowhere here: Grady Bannson (Kharanos), Naleen (Bloodhoof Village), Ansel Fincap (Brill).
-- z checked with `.arpg test height` (Kharanos 403.0, Bloodhoof -8.9, Brill 38.5).
DELETE FROM `creature` WHERE `guid` BETWEEN 9200214 AND 9200216;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(9200214, 63075, 0, 1, 0, 1, 1, -5573.96, -497.58, 403.00, 0, 120, 0, 0),     -- Grady Bannson, Kharanos
(9200215, 63067, 1, 215, 0, 1, 1, -2203.42, -477.23, -8.89, 0, 120, 0, 0),    -- Naleen, Bloodhoof Village
(9200216, 63073, 0, 85, 0, 1, 1, 2204.72, 285.93, 38.54, 0, 120, 0, 0);       -- Ansel Fincap, Brill (z from .arpg test height; the pin's reference spawn floats at 98.6)
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (63067, 63073, 63075);
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES
(63075, 31549), (63075, 31551), (63075, 31822),
(63067, 31573), (63067, 31574), (63067, 31575), (63067, 31831),
(63073, 31576), (63073, 31577), (63073, 31823);
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(63075, 31549), (63075, 31551), (63075, 31822),
(63067, 31573), (63067, 31574), (63067, 31575), (63067, 31831),
(63073, 31576), (63073, 31577), (63073, 31823);

-- Phased areas: spell_area gives players a phase aura there (e.g. Landfall 6371 / 6612: 59074 = phase 4 once Domination
-- Point 32108 / Lion's Landing 32109 is rewarded - exactly when the dailies open; 65141 = phase 2 during the intro), and the
-- stock NPCs / objects there carry those phases. Our hand / generated spawns in such areas were phase 1 only, so a player in
-- the quest's phase could not see them (Bixy, the valves, Daxil, Sky Admiral Rogers, Sezik, ore chunks, supply crates, the
-- pass 19 Krasarang targets in 6369, the Dread Wastes objects 214341 in 6442). Phase 1 + 2 + 4: visible in every state.
-- Found with a check over all our spawns (guid >= 9200000 / 9300000) whose area or zone has a phase aura in spell_area.
UPDATE `creature` SET `phaseMask` = `phaseMask` | 6 WHERE `guid` IN (9200138, 9200139, 9200140, 9200141, 9200143, 9200144, 9200145, 9200146,
  9200147, 9200148, 9200149, 9200150, 9200151, 9200152, 9200153, 9200154, 9200185, 9200186, 9200187, 9200204, 9200205, 9200206);
UPDATE `gameobject` SET `phaseMask` = `phaseMask` | 6 WHERE `guid` IN (9300004, 9300005, 9300007, 9300009, 9300011, 9300012, 9300013,
  9300014, 9300015, 9300016, 9300017, 9300020, 9300021, 9300022, 9300023, 9300025, 9300026, 9300028, 9300029, 9300030, 9300031,
  9300032, 9300033, 9300115, 9300117, 9300119, 9300120, 9300121) OR `guid` BETWEEN 9300122 AND 9300138;
