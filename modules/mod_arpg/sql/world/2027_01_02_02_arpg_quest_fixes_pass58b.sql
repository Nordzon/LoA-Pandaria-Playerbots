-- Quest pass 58, follow-up: 12069 Return of the High Chief. An elite corpse keeps its spawn for 5 minutes on top of the respawn time, so
-- Roanauk and the Under-King stayed away for about 8 minutes and a key used in between was wasted. Corpse time 20 s. Idempotent.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (26608, 26654) AND `id` = 20;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(26608, 0, 20, 0, 11, 100, 116, 20, 1, 'Under-King - spawn - short corpse time'),
(26654, 0, 20, 0, 11, 100, 116, 20, 1, 'Roanauk - spawn - short corpse time');
UPDATE `creature` SET `spawntimesecs` = 40 WHERE `id` IN (26608, 26654) AND `map` = 571;
-- Arpg.Respawn.MinSeconds (180) raises those 40 s unless they count as named quest mobs (Arpg.Respawn.NamedQuestSeconds, 30).
DELETE FROM `arpg_named_quest_mob` WHERE `entry` IN (26608, 26654);
INSERT INTO `arpg_named_quest_mob` (`entry`, `spawns`, `name`) VALUES (26608, 1, 'Under-King Anub''et''kan'), (26654, 1, 'Roanauk Icemist');
