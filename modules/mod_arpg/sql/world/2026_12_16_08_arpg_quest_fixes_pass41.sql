-- Quest pass 41 (2026-12-16): live quests (Wowhead) with no giver anywhere but a spawned hand-in NPC.

-- Learn To Ride (one copy per race, retail pushes it at level 20): Wowhead's hand-in is the race's riding trainer, spawned here
-- but not linked. The trainer offers and takes it (pattern of passes 13 / 14).
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES
(4732, 32618), (20914, 32661), (4772, 32662), (7954, 32663), (4753, 32664),
(70301, 32667), (16280, 32668), (4752, 32669), (3690, 32670), (7953, 32671), (4773, 32672), (48513, 32673);
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(4732, 32618), (20914, 32661), (4772, 32662), (7954, 32663), (4753, 32664),
(70301, 32667), (16280, 32668), (4752, 32669), (3690, 32670), (7953, 32671), (4773, 32672), (48513, 32673);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (4732, 20914, 4772, 7954, 4753, 70301, 16280, 4752, 3690, 7953, 4773, 48513);

-- 28064 Welcome to the Brotherhood (Searing Gorge): pushed after 28062 (RewardNextQuest), whose giver Overseer Oilfist also
-- takes 28064 in; chain push gap - Oilfist offers it.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (14625, 28064);

-- 32816 Path of the Last Emperor (+ 2 more quests): Seer Hao Pham Roo's only spawn is phase 2, and nothing (spell_area,
-- phase_definitions, phase_area) gives phase 2 in his area (Kun-Lai 6175), so nobody could see him. Phase 1 added.
UPDATE `creature` SET `phaseMask` = `phaseMask` | 1 WHERE `guid` = 510068 AND `id` = 70980;
