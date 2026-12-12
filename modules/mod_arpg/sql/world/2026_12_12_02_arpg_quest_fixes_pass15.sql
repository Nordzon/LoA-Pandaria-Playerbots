-- ARPG quest pass 15 (2026-12-12, unattended): capitals / dungeons audit (docs/OTHER-ZONES-QUEST-AUDIT.md). Idempotent.
-- Also in this pass (C++, `// ARPG:`): BRD Razal'blade -> Prospector Seymour for Alliance groups (27568 / 27569).

-- 26830 Traitor's Bait (Orgrimmar, Garrosh): retail = confront Sauranok the Mystic 44120, he is unmasked and fights.
-- The scene (tracker 44132) is not scripted. APPROX: talking to Sauranok with the quest reveals his guilt (both credits).
UPDATE creature_template SET npcflag = npcflag | 1, AIName = 'SmartAI' WHERE entry = 44120;
DELETE FROM smart_scripts WHERE source_type = 0 AND entryorguid = 44120 AND id IN (50, 51);
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3, target_x,
  target_y, target_z, target_o, comment) VALUES
(44120, 0, 50, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 44132, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 26830 Traitor''s Bait: hello = guilt revealed'),
(44120, 0, 51, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 44120, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 26830 Traitor''s Bait: hello = Sauranok dealt with');
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 22 AND SourceEntry = 44120 AND SourceGroup IN (51, 52);
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
  ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorType, ErrorTextId, ScriptName, Comment) VALUES
(22, 51, 44120, 0, 0, 9, 0, 26830, 0, 0, 0, 0, 0, '', 'ARPG 26830: only with the quest taken'),
(22, 52, 44120, 0, 0, 9, 0, 26830, 0, 0, 0, 0, 0, '', 'ARPG 26830: only with the quest taken');

-- 30105 The Twilight Prophet (Hour of Twilight, from the missive): the unmasking (credit 57854) is a boss-fight scene.
-- APPROX: killing Archbishop Benedictus 54938 (the prophet) counts.
DELETE FROM arpg_quest_kill_credit WHERE quest_id = 30105;
INSERT INTO arpg_quest_kill_credit (creature_entry, quest_id, credit_entry, amount, comment)
VALUES (54938, 30105, 57854, 1, 'APPROX 30105 The Twilight Prophet: Benedictus killed = unmasked');

-- Quest givers / enders flagged NOT_SELECTABLE (unit_flags 0x02000000): the player cannot click them.
--   9503 Private Rocknot (BRD, 4295 Rocknot's Ale hand-in): TrinityCore's template has 0.
--   39218 Bael'dun Survivor (25153 Bael'dun Rescue giver; the pass-2 "talk = rescued" credit): 33 of 34 spawns had the flag,
--   so only one survivor could be rescued (10 needed).
UPDATE creature_template SET unit_flags = unit_flags & ~0x02000000 WHERE entry IN (9503, 39218);
