-- ARPG quest pass 11 (q6-classic-quests, tier 2: simple scripts / approximations for parked quests). Idempotent.

-- 26193 Defending the Rift (Abyssal Depths): hand-in Captain Taylor 44490 only exists in the Abyssal Breach battle event.
-- APPROX: spawn him standing next to Hydrius (Wowhead pin, 3.6 yd from Hydrius' spawn, same z). Neutral faction so both
-- sides can hand in (template faction 1802 is Alliance-only and he has no other spawn).
UPDATE creature_template SET faction = 35 WHERE entry = 44490;
DELETE FROM creature WHERE guid = 9200135;
INSERT INTO creature (guid, id, map, spawnMask, phaseMask, position_x, position_y, position_z, orientation, spawntimesecs, wander_distance, MovementType)
VALUES (9200135, 44490, 0, 1, 1, -5840.78, 5397.13, -1216.09, 0.8, 300, 0, 0);

-- 26971 The Binding (Deepholm): High Priestess Lorthuna 43837 appears only in a scripted encounter.
-- APPROX: Earthcaller Torunscar 43835 summons her 27 yd south (Wowhead pin) when the player accepts the quest; she despawns
-- 2 min after leaving combat, so re-accepting (abandon + take again) brings her back.
UPDATE creature_template SET AIName = 'SmartAI' WHERE entry = 43835;
DELETE FROM smart_scripts WHERE entryorguid = 43835 AND source_type = 0 AND id = 0;
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3,
  target_x, target_y, target_z, target_o, comment)
VALUES (43835, 0, 0, 0, 19, 0, 100, 0, 26971, 0, 0, 0, 12, 43837, 4, 120000, 0, 0, 0, 8, 0, 0, 0,
  1000.63, 512.28, -49.25, 1.57, 'ARPG 26971 The Binding: on quest accept summon High Priestess Lorthuna');

-- 11022 Speak with Mog'dorg (Blade's Edge): giver Bladespire Supplicant 23053 is only summoned by the Ogri'la event.
-- APPROX: one standing supplicant at the Circle of Blood (Wowhead pin, terrain z). Faction 35: the template's 1780 is the
-- hostile Bladespire faction (TrinityCore switches it on summon).
UPDATE creature_template SET faction = 35 WHERE entry = 23053;
DELETE FROM creature WHERE guid = 9200136;
INSERT INTO creature (guid, id, map, spawnMask, phaseMask, position_x, position_y, position_z, orientation, spawntimesecs, wander_distance, MovementType)
VALUES (9200136, 23053, 530, 1, 1, 2672.33, 5796.98, -16.47, 0.0, 300, 0, 0);

-- 10168 What the Soul Sees (Auchenai Crypts): giver D'ore 19412 is summoned by Exarch Maladaar's C++ JustDied, but at
-- position (0,0,0), so nobody ever sees him. APPROX: a standing D'ore 8 yd behind Maladaar's spawn (same floor z, both
-- difficulties like the boss). He is immune to players and NPCs (unit_flags 768), so he never joins the fight.
DELETE FROM creature WHERE guid = 9200137;
INSERT INTO creature (guid, id, map, spawnMask, phaseMask, position_x, position_y, position_z, orientation, spawntimesecs, wander_distance, MovementType)
VALUES (9200137, 19412, 558, 6, 1, 73.58, -387.74, 26.59, 3.17, 300, 0, 0);

-- 10911 Fire At Will! (Blade's Edge, Death's Door): the real quest is a vehicle (take over a Fel Cannon, shell each
-- warp-gate). The cannon vehicle script is missing. APPROX: reach each warp-gate (within 30 yd, they stand on ledges)
-- and it counts as destroyed. South gate 22472 -> 22504, north gate 22471 -> 22503.
DELETE FROM arpg_quest_pass_credit WHERE quest_id = 10911;
INSERT INTO arpg_quest_pass_credit (creature_entry, `range`, quest_id, credit_entry, need_objective, amount, comment) VALUES
(22472, 30, 10911, 22504, 252558, 1, 'APPROX 10911 Fire At Will!: reach the South Warp-Gate (cannon vehicle missing)'),
(22471, 30, 10911, 22503, 252559, 1, 'APPROX 10911 Fire At Will!: reach the North Warp-Gate (cannon vehicle missing)');

-- 12270 Shred the Alliance (Grizzly Hills): the real quest has you drive 3 Broken-down Shredders (vehicle) back to Grekk;
-- the delivery script (spell 48610) is missing. APPROX: walk up to 3 different Broken-down Shredders 27354 (within 5 yd,
-- each spawn counts once) to "acquire" them, then hand in to Grekk as usual.
DELETE FROM arpg_quest_pass_credit WHERE quest_id = 12270;
INSERT INTO arpg_quest_pass_credit (creature_entry, `range`, quest_id, credit_entry, need_objective, amount, comment) VALUES
(27354, 5, 12270, 27396, 263449, 1, 'APPROX 12270 Shred the Alliance: reach a Broken-down Shredder (delivery vehicle script missing)');

-- 25949 Blood and Thunder! (Kelp'thar Forest): the real quest is a scripted naga assault on The Immortal Coil (event
-- credit spell 78014 missing). APPROX: kill one of the Zin'jatar Raiders 41781 attacking the ship (13 spawns, only at the
-- Immortal Coil) to count as the defense.
-- 28043 How to Maim Your Dragon (Twilight Highlands): the real quest baits a drake, weakens it and rides it back
-- (vehicle). APPROX: defeating a Baited Black Drake 47422 or a Highland Black Drake 47391 (the roost's drakes) counts
-- as captured; hand in at Bloodgulch as usual.
DELETE FROM arpg_quest_kill_credit WHERE quest_id IN (25949, 28043);
INSERT INTO arpg_quest_kill_credit (creature_entry, quest_id, credit_entry, amount, comment) VALUES
(41781, 25949, 41759, 1, 'APPROX 25949 Blood and Thunder!: Zin''jatar Raider at the Immortal Coil'),
(47422, 28043, 47416, 1, 'APPROX 28043 How to Maim Your Dragon: Baited Black Drake defeated'),
(47391, 28043, 47416, 1, 'APPROX 28043 How to Maim Your Dragon: Highland Black Drake defeated');

-- 27715 The Day that Deathwing Came: What Really Happened (Badlands): the real quest plays Martek's story as a scripted
-- ride (credit spells 87876-87895, no caster). APPROX: talking to Martek the Exiled 4618 with the quest gives all four
-- story credits (47123, 47178, 47179, 46471). KILLEDMONSTER only counts for a player who has the quest.
UPDATE creature_template SET AIName = 'SmartAI' WHERE entry = 4618;
DELETE FROM smart_scripts WHERE entryorguid = 4618 AND source_type = 0 AND id BETWEEN 0 AND 3;
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3,
  target_x, target_y, target_z, target_o, comment) VALUES
(4618, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47123, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27715 Martek: on hello story credit 1'),
(4618, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47178, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27715 Martek: on hello canyon credit'),
(4618, 0, 2, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 47179, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27715 Martek: on hello mountain credit'),
(4618, 0, 3, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 46471, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 27715 Martek: on hello story credit 4');

-- 26629 Seeing Where Your Loyalties Lie (Booty Bay): the head item 59146 comes from a scripted scene we do not have.
-- APPROX: Fleet Master Seahorn 2487 hands you "his head" when you talk to him with the quest (SmartAI id 8, hello ->
-- ADD_ITEM, gated by a QUEST_TAKEN condition; the item is unique, so talking again gives nothing more).
DELETE FROM smart_scripts WHERE entryorguid = 2487 AND source_type = 0 AND id = 8;
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3,
  target_x, target_y, target_z, target_o, comment)
VALUES (2487, 0, 8, 0, 64, 0, 100, 0, 0, 0, 0, 0, 56, 59146, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
  'APPROX 26629 Seahorn: on hello give Head of Fleet Master Seahorn (quest taken)');
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 22 AND SourceGroup = 9 AND SourceEntry = 2487 AND SourceId = 0;
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
  ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorType, ErrorTextId, ScriptName, Comment)
VALUES (22, 9, 2487, 0, 0, 9, 0, 26629, 0, 0, 0, 0, 0, '', 'ARPG 26629: Seahorn gives his head only with the quest taken');

-- 28486 Salhet's Gambit (Uldum): the real quest is an escort of Ramkahen rangers up to the ridge next to Neferset City
-- (credit 49250 has no source). APPROX: reaching Sunwatcher's Ridge (area 5665, ~200 yd from Salhet, where the Ramkahen
-- Marksmen stand afterwards) secures the higher ground.
DELETE FROM arpg_quest_area_credit WHERE quest_id = 28486;
INSERT INTO arpg_quest_area_credit (area_id, quest_id, credit_entry, comment) VALUES
(5665, 28486, 49250, 'APPROX 28486 Salhet''s Gambit: reach Sunwatcher''s Ridge (escort script missing)');

-- 13342 / 13344 / 13358 / 13365 Not a Bug (Icecrown): collect 5 Dark Matter with the Rod of Siphoning (works: rod aura
-- 60528 -> 60531 creates Dark Matter on the Enslaved Minion Bunnies) and summon a Dark Messenger with them; the summon
-- spell 60563 has no caster. APPROX: the Dark Messenger 32316 already stands at Aldur'thar; walking up to him (10 yd)
-- counts as summoned.
DELETE FROM arpg_quest_pass_credit WHERE quest_id IN (13342, 13344, 13358, 13365);
INSERT INTO arpg_quest_pass_credit (creature_entry, `range`, quest_id, credit_entry, need_objective, amount, comment) VALUES
(32316, 10, 13342, 32314, 264133, 1, 'APPROX 13342 Not a Bug: reach the Dark Messenger (summon spell has no caster)'),
(32316, 10, 13344, 32314, 264003, 1, 'APPROX 13344 Not a Bug: reach the Dark Messenger (summon spell has no caster)'),
(32316, 10, 13358, 32314, 264193, 1, 'APPROX 13358 Not a Bug: reach the Dark Messenger (summon spell has no caster)'),
(32316, 10, 13365, 32314, 263609, 1, 'APPROX 13365 Not a Bug: reach the Dark Messenger (summon spell has no caster)');

-- 13364 / 13403 Tirion's Gambit (Icecrown): the real quest is a long scripted scene at the Cathedral of Darkness (event
-- credit spell 61487 has no caster). APPROX: reaching the Cathedral of Darkness (area 4521) with the quest counts as
-- having met Tirion there; hand in to Tirion at Crusaders' Pinnacle as usual.
DELETE FROM arpg_quest_area_credit WHERE quest_id IN (13364, 13403);
INSERT INTO arpg_quest_area_credit (area_id, quest_id, credit_entry, comment) VALUES
(4521, 13364, 32648, 'APPROX 13364 Tirion''s Gambit: reach the Cathedral of Darkness (scripted scene missing)'),
(4521, 13403, 32648, 'APPROX 13403 Tirion''s Gambit: reach the Cathedral of Darkness (scripted scene missing)');

-- 28598 Aiming High (Twilight Highlands): Fargo's cannon fires you onto the flying Skyshredder (vehicle + transport scene,
-- credit spell 91672 missing); nothing on the zeppelin can be reached on foot. APPROX: talking to Fargo Flintlocke 49020
-- with the quest gives both credits (launched + Skyshredder destroyed).
UPDATE creature_template SET AIName = 'SmartAI' WHERE entry = 49020;
DELETE FROM smart_scripts WHERE entryorguid = 49020 AND source_type = 0 AND id IN (0, 1);
INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
  event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
  action_param4, action_param5, action_param6, target_type, target_param1, target_param2, target_param3,
  target_x, target_y, target_z, target_o, comment) VALUES
(49020, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 49180, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 28598 Fargo: on hello launched credit'),
(49020, 0, 1, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 49212, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'APPROX 28598 Fargo: on hello Skyshredder destroyed credit');

-- 28622 Three if by Air (Uldum): Harrison's Signal Flares (spell 91957, dummy) target the three Signal Flare Position
-- bunnies on the Temple of Uldum (49211 / 49215 / 49216, spawned); the dummy has no script. Using the flares at a spot
-- gives that spot's credit (01 / 02 / 03).
DELETE FROM arpg_quest_spell_near_credit WHERE spell_id = 91957;
INSERT INTO arpg_quest_spell_near_credit (spell_id, creature_entry, `range`, credit_entry, comment) VALUES
(91957, 49211, 12, 49221, '28622 Three if by Air: flare at the first Signal Flare Position'),
(91957, 49215, 12, 49222, '28622 Three if by Air: flare at the second Signal Flare Position'),
(91957, 49216, 12, 49223, '28622 Three if by Air: flare at the third Signal Flare Position');
DELETE FROM spell_script_names WHERE ScriptName = 'spell_arpg_quest_credit';
INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT spell_id, 'spell_arpg_quest_credit' FROM arpg_quest_spell_credit
UNION SELECT spell_id, 'spell_arpg_quest_credit' FROM arpg_quest_spell_near_credit;
