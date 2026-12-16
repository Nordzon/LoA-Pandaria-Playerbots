-- ARPG quest fixes, pass 43 (2026-12-16, unattended run). Idempotent.

-- TDB hand-in links for spawned, friendly NPCs on quests that are offered in our world but have no hand-in here
-- (re-run of the pass 17 "TDB links for all zones" check: the pet-trainer Level Up! quests became reachable in passes 39-40).
-- Most of these are auto-submit (0x100000) and could already be completed from the log; the link adds the normal hand-in.
-- Left out: TDB "starters" that are hostile mobs (Kalaran 46859, Darkflight Soldier 46915, Angry Blight Slime 48319), the
-- unselectable Flourishing Protector 48241 (28228) and the hostile Monkey King copy 68544.
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(41402, 25707),  -- The Future of the Rockpool -> Abandoned Bloodwash Crate
(46852, 27828),  -- Eric, the Utility Dwarf -> Eric "The Swift"
(46853, 27834),  -- Baelog, the Glass Cannon -> Baelog
(46854, 27835),  -- Olaf, the Big Fella' -> Olaf
(47011, 27891),  -- Amakkar, Jack of All Trades -> Amakkar
(47018, 27892),  -- Jurrix the Striker -> Jurrix Whitemane
(47013, 27893),  -- Gargal, the Behemoth -> Gargal
(63014, 31785),  -- Level Up! -> Marcus Jensen
(63596, 31821),  -- Level Up! -> Audrey Burnhep
(63077, 31825),  -- Level Up! -> Lehna
(63626, 31827),  -- Level Up! -> Varzok
(63086, 31828),  -- Level Up! -> Matty
(63061, 31830),  -- Level Up! -> Narzak
(63083, 31832),  -- Level Up! -> Will Larsons
(67628, 32133),  -- Sentry Wards -> Shademaster Kiryn
(67534, 32139),  -- Stacked! -> Zino "The Shredder" Quickchop
(68166, 32154),  -- Burn Out! -> Sully "The Pickle" McLeary
(68538, 32336),  -- The Handle -> The Monkey King
(68538, 32337),  -- The Head -> The Monkey King
(68538, 32338),  -- The Harmonic Ointment -> The Monkey King
(67990, 32589),  -- Life Blood -> Lor'themar Theron
(67992, 32599);  -- Securing A Future -> Lady Jaina Proudmoore

-- 29703 Barrel of Monkies (Jade Forest, auto-accept): its only hand-in Sally Fizzlefury 55143 has no questgiver flag (npcflag 208,
--    TDB 209), so the client shows no turn-in on her. Add npcflag 2.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 55143;

-- Pet battle tutorial: On The Mend 31549 / 31553 / 31568 are locked behind Learning the Ropes 31548 / 31552 / 31556, which
--    nobody offered (TDB lists only the hand-in). Every other trainer gives and takes its own Learning the Ropes (31571 ...
--    31591, pass 40), so these three trainers do the same.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (63075, 31548), (63070, 31552), (63077, 31556);
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES (63075, 31548), (63070, 31552), (63077, 31556);

-- Chain push gaps (pass 14 rule: Player::GetNextQuest pushes RewardNextQuest only when the NPC that took the previous quest
--    also starts the next one). Next quests with no starter anywhere: the previous quest's ender starts them; hand-ins from TDB.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES
(67386, 32142),  -- Send A Message -> We Will Rock You (Sky Admiral Rogers; TDB starter too)
(68025, 32320),  -- Find Thrall! -> The Horde Is Family (Thrall; TDB starter too)
(63083, 31583),  -- Learning the Ropes -> On The Mend (Will Larsons)
(63073, 31578),  -- Level Up! -> Got one! (Ansel Fincap)
(61962, 32815),  -- The Warchief and the Darkness -> The Old Seer (Lorewalker Cho; hand-in Seer Hao Pham Roo)
(22112, 10871),  -- Zuluhed the Whacked -> Ally of the Netherwing (Karynaku)
(63272, 31148);  -- Tiger Palm -> Novice Elreth (Ting, Strong of Stomach; hand-in Novice Elreth)
INSERT IGNORE INTO `creature_questender` (`id`, `quest`) VALUES
(67386, 32142), (68025, 32320), (63083, 31583), (63073, 31578), (22113, 10871);
