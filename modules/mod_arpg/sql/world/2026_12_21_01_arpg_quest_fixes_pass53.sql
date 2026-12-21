-- Quest pass 53 (2026-12-21): hand-in for 25707 "The Future of the Rockpool".
-- Retail has no hand-in NPC: the quest is finished from the quest log, and its only "ender" is the dragged crate
-- (41402), whose "?" floats far out at sea. Owner 2026-12-21: hand it in at Neptool (41354), like the rest of the
-- Rockpool chain (25702-25706). The crate stays an ender as well (TDB link).
DELETE FROM `creature_questender` WHERE `id` = 41354 AND `quest` = 25707;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (41354, 25707);
