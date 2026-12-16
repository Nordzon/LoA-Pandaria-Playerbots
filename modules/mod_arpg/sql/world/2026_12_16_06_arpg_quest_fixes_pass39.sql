-- Quest pass 39 (2026-12-16): Operation Shieldwall campaign items (The Head, Legacy of the Korune).

-- 32337 The Head (The Monkey King): "Find the Royal Finder" (talk-to, 68554: one spawn west of the Heartland, but npcflag 0 and
--    hostile, so nobody could talk to it) and "Recover the Mallet Head" (92560: no source in our DB or on Wowhead). The quest
--    text: the virmen Skiggit took the head and its wikket worships it in a hollow. Skiggit (68547) is spawned ~100 yd from the
--    Royal Finder. APPROX: Skiggit drops the Mallet Head (quest drop); the Royal Finder can be talked to (Arpg.Quest.TalkOnHello).
UPDATE `creature_template` SET `faction` = 35, `npcflag` = `npcflag` | 1 WHERE `entry` = 68554;
UPDATE `creature_template` SET `lootid` = `entry` WHERE `entry` = 68547 AND `lootid` = 0;
UPDATE `creature_template` SET `lootid` = 68547 WHERE `entry` = 468547 AND `lootid` = 0;   -- its Champion copy (made while lootid was 0)
DELETE FROM `creature_loot_template` WHERE (`entry`, `item`) IN ((68547, 92560), (68410, 92802));
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`) VALUES
(68547, 92560, -100, 'REGULAR', 0, 1, 1),  -- APPROX: Skiggit: Mallet Head (32337)
-- 32379 Legacy of the Korune (Lor'themar): "find any clues in the area"; Korune Orders (Mutilator) and Sealed Korune Artifact
--    (Sha-weaver) drop since pass 19, the third clue Legacy of the Korune (92802) had no source anywhere.
--    APPROX: the Korune Sha-weavers at the same camp drop it too.
(68410, 92802, -100, 'REGULAR', 0, 1, 1);  -- APPROX: Korune Sha-weaver: Legacy of the Korune (32379)

-- 32401 Breath of Darkest Shadow (Alliance, Anduin): the fight at the Divine Bell. The Ishi objective (68936, hidden; Wowhead's
--    only Ishi pin is exactly on the spawned Incarnation of Hatred 68877) and "Destroy the Divine Bell" (68873: spawned, but
--    not selectable, so it can never be hit). APPROX: killing the Incarnation of Hatred gives both.
DELETE FROM `arpg_quest_kill_credit` WHERE `creature_entry` = 68877 AND `quest_id` = 32401;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(68877, 32401, 68936, 1, 'APPROX: 32401 Breath of Darkest Shadow: Incarnation of Hatred slain = Ishi objective'),
(68877, 32401, 68873, 1, 'APPROX: 32401 Breath of Darkest Shadow: Incarnation of Hatred slain = Divine Bell destroyed');

-- Pass 38 spawn heights, checked with `.arpg test height` after it went live (terrain under the pin).
UPDATE `creature` SET `position_z` = 0.80 WHERE `guid` = 9200204;     -- Bixy (32236), was 0.32
UPDATE `gameobject` SET `position_z` = 0.37 WHERE `guid` = 9300135;   -- Faulty Valve, was 5.61 (floating)
UPDATE `gameobject` SET `position_z` = 1.49 WHERE `guid` = 9300134;   -- Faulty Valve, was 0.99
UPDATE `gameobject` SET `position_z` = 0.65 WHERE `guid` = 9300138;   -- Faulty Valve, was 2.65 (floating)

-- 33230 A Flash of Bronze... (Horde, Timeless Isle intro): pushed after A Timeless Tour (33161, Kairoz) on retail; nobody offers
--    it here (Wowhead lists no giver), and Journey to the Timeless Isle (Horde) 33232 needs it. Chain push gap: Kairoz, who takes
--    33161 in, offers it.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (72870, 33230);

-- 32399 Breath of Darkest Shadow (Horde side of the same fight): "Defeat Anduin Wrynn" is the same unselectable bell bunny
--    (68873) and Anduin (68987) is immune to players. APPROX: killing Blademaster Ishi (68225, spawned at the bell) gives it.
DELETE FROM `arpg_quest_kill_credit` WHERE `creature_entry` = 68225 AND `quest_id` = 32399;
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
(68225, 32399, 68873, 1, 'APPROX: 32399 Breath of Darkest Shadow: Blademaster Ishi slain = Anduin defeated');

-- 30615 A Zandalari Troll? (Kun-Lai, Horde copy of 30596): area-pushed on retail, nobody offers it here, so Pandaren Prisoners
--    30655 stayed locked. Pass 14 gave the Alliance copy its hand-in NPC (Mishka) as giver; same here: Shademaster Kiryn.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (59449, 30615);

-- Battle-pet tutorial variants (Got one! / On The Mend, per pet trainer): Wowhead lists the trainer as giver and hand-in; ours
--    only had the hand-in link, so these copies were never offered.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES
(63077, 31569),   -- Lehna: Got one!
(63080, 31581),   -- Jarson Everlong: Got one!
(63086, 31587),   -- Matty: Got one!
(63061, 31572),   -- Narzak: On The Mend
(63080, 31580),   -- Jarson Everlong: On The Mend
(63086, 31586);   -- Matty: On The Mend
