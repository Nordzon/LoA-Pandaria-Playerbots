-- q6-classic-quests, pass 5 (2026-12-10, owner asleep): "scout / search / enter X" objectives whose credit bunny or area
-- trigger is missing (no spawns in our DB, TrinityCore TDB or Wowhead pins). Entering the named area with the quest open
-- gives the credit (arpg_quest_area_credit; area ids from AreaTable.dbc). Only the objectives that had no source are listed.
-- Several quests (Alliance / Horde copies) share one area credit: the key becomes (area, quest, credit). Repeatable: it drops
-- whatever key the table has and adds this one.
ALTER TABLE `arpg_quest_area_credit` DROP PRIMARY KEY, ADD PRIMARY KEY (`area_id`, `quest_id`, `credit_entry`);
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (25582, 25955, 25754, 25965, 25626, 26135, 27646, 26811, 26813);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
-- Vashj'ir, Shimmering Expanse ruins
(5089, 25582, 40963, '25582 A Better Vantage: Quel''Dormir Gardens = northern gardens scouted'),
(5089, 25955, 40963, '25955 A Better Vantage: Quel''Dormir Gardens = northern gardens scouted'),
(5090, 25754, 41304, '25754 Gauging Success: Nar''shola Terrace = tunnel to the north scouted'),
(5090, 25965, 41304, '25965 Gauging Success: Nar''shola Terrace = tunnel to the north scouted'),
(5124, 25626, 41982, '25626 Visions of the Past: Rise from the Deep: Quel''Dormir Temple infiltrated'),
(5124, 26135, 41982, '26135 Visions of the Past: Rise from the Deep: Quel''Dormir Temple infiltrated'),
-- Twilight Highlands
(5485, 27646, 46599, '27646 Finding Beak: Dunwald Hovel = southern cellar searched'),
(5485, 27646, 46600, '27646 Finding Beak: Dunwald Hovel = northwestern cellar searched'),
-- Northern Stranglethorn: Zanzil's Portal is not scripted; entering Zul'Gurub (instance area 1977) counts
(1977, 26811, 43253, '26811 Through the Troll Hole: entered Zul''Gurub'),
(1977, 26813, 43321, '26813 Plunging Into Zul''Gurub: entered Zul''Gurub');
