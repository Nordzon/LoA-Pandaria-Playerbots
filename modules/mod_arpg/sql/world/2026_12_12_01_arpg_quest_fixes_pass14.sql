-- ARPG quest pass 14 (2026-12-12, unattended): Pandaria quests whose retail start is a push we do not have.
-- Idempotent. Wowhead check 2026-12-12 (wowhead_quests.py): all of these are live.

-- 1) Monk "The Peak of Serenity - Continue / Complete Your Training" (31857-31861, 31989): retail pushes them at monk
--    levels 40/50/60/70/80/90; nobody offers them here, which locks the Peak training chain behind them
--    (31835-31839 Continue Your Training: Master X, 31944 The Final Test have them as PrevQuest).
--    APPROX: every monk trainer outside the Peak (both factions, Wandering Isle, capitals) and Master Hight offer them.
DELETE FROM creature_queststarter WHERE quest IN (31857, 31858, 31859, 31860, 31861, 31989);
INSERT INTO creature_queststarter (id, quest)
SELECT t.entry, q.quest FROM
  (SELECT 62321 entry UNION SELECT 62393 UNION SELECT 62419 UNION SELECT 62425 UNION SELECT 62445 UNION SELECT 62450
   UNION SELECT 62462 UNION SELECT 62463 UNION SELECT 62464 UNION SELECT 63238 UNION SELECT 63258 UNION SELECT 63272
   UNION SELECT 63285 UNION SELECT 63296 UNION SELECT 63310 UNION SELECT 63327 UNION SELECT 63331 UNION SELECT 63332
   UNION SELECT 63335 UNION SELECT 66260) t
  CROSS JOIN (SELECT 31857 quest UNION SELECT 31858 UNION SELECT 31859 UNION SELECT 31860 UNION SELECT 31861 UNION SELECT 31989) q;
-- trainers that were not quest givers yet (npcflag 1 gossip only) need the quest-giver flag 2
UPDATE creature_template SET npcflag = npcflag | 2
 WHERE entry IN (62393, 62419, 62425, 62445, 62450, 62462, 62463, 62464, 66260);

-- 2) Area-pushed / loot-pushed quests: the hand-in NPC offers them as well (pattern of pass 13).
--    30587 Yakity Yak (Kun-Lai, pushed at Muskpaw Ranch)            -> Lao Muskpaw 59353
--    30596 A Zandalari Troll? (Kun-Lai, pushed after the mogu statues) -> Mishka 59451 (unlocks 30650 Pandaren Prisoners)
--    32461 The Order of the Cloud Serpent (pushed by looting a serpent egg/mount) -> Instructor Skythorn 58228
DELETE FROM creature_queststarter WHERE quest IN (30587, 30596, 32461);
INSERT INTO creature_queststarter (id, quest) VALUES (59353, 30587), (59451, 30596), (58228, 32461);

-- 3) 30317 Water, Water Everywhere (Farmer Fung daily, Halfhill): retail = borrow a kite from Wing Nga 60231 and water
--    35 Dusty Spots (59574) from the air. The kite vehicle and the Dusty Spot positions are not in any data we have.
--    APPROX: walking up to Wing Nga with the quest gives all 35 credits (once per spawn per login).
DELETE FROM arpg_quest_pass_credit WHERE quest_id = 30317;
INSERT INTO arpg_quest_pass_credit (creature_entry, `range`, quest_id, credit_entry, need_objective, amount, comment)
VALUES (60231, 6, 30317, 59574, 0, 35, 'APPROX 30317 Water, Water Everywhere: ask Wing Nga for the kite = fields watered');

-- 4) 30534 A Second Hand (Tillers Shrine 215705): "ask one of your Best Friends to work on Sunsong Ranch" -> credit 59674.
--    APPROX: talking to any Tiller you are Best Friend with (friendship rep 42000 = rank Exalted) gives the credit.
--    Tiller -> faction: Jogu 58710/1273, Ella 58647/1275, Old Hillpaw 58707/1276, Chee Chee 58709/1277, Sho 58708/1278,
--    Haohan 57402/1279, Tina 58761/1280, Gina 58706/1281, Fish 58705/1282, Farmer Fung 57298/1283 (Faction.dbc).
UPDATE creature_template SET AIName = 'SmartAI' WHERE entry IN (58647, 58707, 58708, 58709, 58761) AND AIName = '';
DELETE FROM smart_scripts WHERE source_type = 0 AND id = 50
  AND entryorguid IN (58710, 58647, 58707, 58709, 58708, 57402, 58761, 58706, 58705, 57298);
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3, target_x,
  target_y, target_z, target_o, comment) VALUES
(58710, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Jogu hired'),
(58647, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Ella hired'),
(58707, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Old Hillpaw hired'),
(58709, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Chee Chee hired'),
(58708, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Sho hired'),
(57402, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Haohan hired'),
(58761, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Tina hired'),
(58706, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Gina hired'),
(58705, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Fish hired'),
(57298, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 59674, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 30534 A Second Hand: Best Friend Fung hired');
-- only with the quest taken and only at Best Friend (condition source 22 = SmartAI event; group = id + 1 = 51)
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 22 AND SourceGroup = 51 AND SourceId = 0
  AND SourceEntry IN (58710, 58647, 58707, 58709, 58708, 57402, 58761, 58706, 58705, 57298);
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
  ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorType, ErrorTextId, ScriptName, Comment)
SELECT 22, 51, t.entry, 0, 0, c.ctype, 0, IF(c.ctype = 9, 30534, t.faction), IF(c.ctype = 5, 128, 0), 0, 0, 0, 0, '',
       CONCAT('ARPG 30534: ', IF(c.ctype = 9, 'quest taken', 'Best Friend'))
FROM (SELECT 58710 entry, 1273 faction UNION SELECT 58647, 1275 UNION SELECT 58707, 1276 UNION SELECT 58709, 1277
      UNION SELECT 58708, 1278 UNION SELECT 57402, 1279 UNION SELECT 58761, 1280 UNION SELECT 58706, 1281
      UNION SELECT 58705, 1282 UNION SELECT 57298, 1283) t
CROSS JOIN (SELECT 9 ctype UNION SELECT 5) c;

-- test spot next to Wing Nga 60231 (84-quest-credit pass 14 test)
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('halfhill-wing-nga', 870, -219.5, 461.7, 185.6, 0, 'quest pass 14: next to Wing Nga (30317 kite stand-in)');

-- 5) Chain follow-ups the core never offers: Player::GetNextQuest only pushes RewardNextQuest when the NPC that took the
--    previous quest also *starts* the next one; here nobody starts it, so the chain stops. Real fix: link that NPC.
--    (Found by walking RewardNextQuest from offered quests; of 44 such gaps Wowhead marks 41 cut, these 3 live.)
--    32335 The Greatest Prank        <- 32332/32333/32334 riddles, The Monkey King 68538
--    13825 Clamlette Surprise        <- 6611 To Gadgetzan You Go!, Dirge Quikcleave 40589
--    27636 Just You and Mathias      <- 27502 Up to the Citadel, Master Mathias Shaw 45796 (Twilight Highlands)
DELETE FROM creature_queststarter WHERE quest IN (32335, 13825, 27636);
INSERT INTO creature_queststarter (id, quest) VALUES (68538, 32335), (40589, 13825), (45796, 27636);
UPDATE creature_template SET npcflag = npcflag | 2 WHERE entry IN (68538, 40589, 45796);

-- 6) Class / profession categories (audited for the first time, docs/CLASS-PROF-QUEST-AUDIT.md; 57 of 66 unoffered are cut).
--    13826 Nat Pagle, Angler Extreme (fishing): Wowhead giver = Nat Pagle 12919 (Dustwallow Marsh), link missing.
DELETE FROM creature_queststarter WHERE quest = 13826;
INSERT INTO creature_queststarter (id, quest) VALUES (12919, 13826);

-- 7) Live quests locked behind a cut prerequisite (found by walking PrevQuestID from offered quests; the other 5 such
--    quests are cut themselves). Wowhead 2026-12-12: 29029 Dying Knowledge and 24568 To the Walls! "no longer available",
--    no replacement named; the live quests show no prerequisite. Drop the lock.
--    28126 Dousing the Flames of Protection (Felwood)   was PrevQuestID 29029
--    24573 Honoring the Dead (Southern Barrens)         was PrevQuestID 24568
UPDATE quest_template_addon SET PrevQuestID = 0 WHERE ID = 28126 AND PrevQuestID = 29029;
UPDATE quest_template_addon SET PrevQuestID = 0 WHERE ID = 24573 AND PrevQuestID = 24568;

-- 8) Quest givers / enders without the quest-giver npcflag (2): the client never shows their quests.
--    32683 So You Want to Be a Blacksmith... (Vale): Cullen Hammerbrow 64085 starts + ends it (Wowhead).
--    31679 Extending Our Coverage (Dread Wastes): Wowhead giver Zer'ik 65541 (link missing), ender Zer'ik 65542 / 65543.
UPDATE creature_template SET npcflag = npcflag | 2 WHERE entry IN (64085, 65541, 65542, 65543);
DELETE FROM creature_queststarter WHERE quest = 31679;
INSERT INTO creature_queststarter (id, quest) VALUES (65541, 31679);
