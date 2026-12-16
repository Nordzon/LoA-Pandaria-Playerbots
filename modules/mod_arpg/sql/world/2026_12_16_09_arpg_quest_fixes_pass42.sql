-- ARPG quest fixes, pass 42 (2026-12-16, unattended run, tiers 2/3). Idempotent.

-- 29894 Spirits of the Water (Krasarang, Pearlfin Village; Pearlkeeper Fujin -> Bold Karasshi): "Speak to Elder Lusshan" 56398
--    and "Witness the waterspeaking ceremony" 54894. Neither Lusshan nor Rassharom has a spawn in our DB, TDB or on Wowhead,
--    and the ceremony (105938) is a script. APPROX: walking up to Bold Karasshi (the hand-in, next to the giver) with the
--    quest gives both credits.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 29894;
INSERT INTO `arpg_quest_pass_credit` (`creature_entry`, `range`, `quest_id`, `credit_entry`, `need_objective`, `amount`, `comment`) VALUES
(56222, 10, 29894, 56398, 0, 1, 'APPROX: 29894 Spirits of the Water: reaching Bold Karasshi = Speak to Elder Lusshan'),
(56222, 10, 29894, 54894, 0, 1, 'APPROX: 29894 Spirits of the Water: reaching Bold Karasshi = Witness the waterspeaking ceremony');
DELETE FROM `arpg_test_spot` WHERE `name` = 'pearlfin-karasshi';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('pearlfin-karasshi', 870, -146.2, -2666.0, 1.6, 0, 'quest pass 42: next to Bold Karasshi in Pearlfin Village, 29894');

-- 26812 High Priestess Jeklik (Cape of Stranglethorn, Zul'Gurub; twin of 26553): no hand-in NPC in our DB, TDB or Wowhead.
--    Same fix as 26553 in pass 10: completable from the quest log (QUEST_FLAGS_AUTO_SUBMIT).
UPDATE `quest_template` SET `Flags` = `Flags` | 0x100000 WHERE `ID` = 26812;
