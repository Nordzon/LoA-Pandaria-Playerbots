-- ARPG quest pass 12 (q6-classic-quests, Pandaria leftovers). Idempotent.

-- 29726 SI:7 Report: Hostile Natives (Jade Forest): Little Lu's report is a scripted walk with several Little Lu copies;
-- the Suspicious Jade Statue step (credit 55380) has no spawn and no pins. APPROX: talking to Little Lu 55284 with the
-- quest gives that step; the other steps (object 209615, Lifelike statue 55378, 55381) work as before.
UPDATE creature_template SET AIName = 'SmartAI' WHERE entry = 55284;
DELETE FROM smart_scripts WHERE entryorguid = 55284 AND source_type = 0 AND id = 0;
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3,
  target_x, target_y, target_z, target_o, comment)
VALUES (55284, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 55380, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'APPROX 29726 Little Lu: on hello Suspicious Jade Statue credit');

-- 29898 Sacred Waters (Jade Forest, Den of Sorrow): the four Sacred Bowl objects are in no DB and have no pins; the
-- giver stands inside the Den already, so an area credit would never fire. APPROX: reaching the pool at the bottom of the
-- cave (where the Emerald Fenflies 59351 hover, z 29-38) collects all four waters.
DELETE FROM arpg_quest_pass_credit WHERE quest_id = 29898;
INSERT INTO arpg_quest_pass_credit (creature_entry, `range`, quest_id, credit_entry, need_objective, amount, comment) VALUES
(59351, 20, 29898, 56457, 253312, 1, 'APPROX 29898 Sacred Waters: bottom pool of the Den of Sorrow (bowl 1)'),
(59351, 20, 29898, 56458, 253313, 1, 'APPROX 29898 Sacred Waters: bottom pool of the Den of Sorrow (bowl 2)'),
(59351, 20, 29898, 56459, 253314, 1, 'APPROX 29898 Sacred Waters: bottom pool of the Den of Sorrow (bowl 3)'),
(59351, 20, 29898, 56460, 253315, 1, 'APPROX 29898 Sacred Waters: bottom pool of the Den of Sorrow (bowl 4)');

-- 14018 He Who Would Be Forgiven (Ashenvale, Alliance): no giver / hand-in in our DB; Wowhead: Pelturas Whitemoon 3894
-- gives it, Avrus Illwhisper 34335 takes it (both spawned). Found by checking the lower-zone "not offered" lists on Wowhead
-- (148 quests: the rest are cut or start from items / events).
DELETE FROM creature_queststarter WHERE quest = 14018;
INSERT INTO creature_queststarter (id, quest) VALUES (3894, 14018);
DELETE FROM creature_questender WHERE quest = 14018;
INSERT INTO creature_questender (id, quest) VALUES (34335, 14018);
