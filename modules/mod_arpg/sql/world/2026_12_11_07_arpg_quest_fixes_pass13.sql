-- ARPG quest pass 13 (q6-classic-quests): kill quests that were pushed on entering the area (auto-accept flag, the push
-- is missing), so nobody offers them. Wowhead lists only the hand-in NPC, who stands on the spot.
-- APPROX: the hand-in NPC offers the quest as well (faction comes from the quest's AllowableRaces).
--   26105 Claim Korthun's End (Alliance, Abyssal Depths)  -> Jorlan Trueblade 41665
--   26124 Secure Seabrush (Horde, Abyssal Depths)          -> Blood Guard Toldrek 41668
--   25542 Circle the Wagons... er, Boats (Alliance, Thousand Needles) -> Jinky Twizzlefixxit 40475
--   25543 Circle the Wagons... er, Boats (Horde, Thousand Needles)    -> Razzeric 40487
DELETE FROM creature_queststarter WHERE quest IN (26105, 26124, 25542, 25543);
INSERT INTO creature_queststarter (id, quest) VALUES (41665, 26105), (41668, 26124), (40475, 25542), (40487, 25543);
