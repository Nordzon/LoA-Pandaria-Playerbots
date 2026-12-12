-- Quest pass 21 (2026-12-12): Firelands invasion dailies (Mount Hyjal / Molten Front) whose credit came from a scripted item,
-- trap or vehicle form that is not scripted here. APPROX: the matching kill counts while the quest is taken.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` IN (29164, 29192, 29297, 29299);
INSERT INTO `arpg_quest_kill_credit` (`creature_entry`, `quest_id`, `credit_entry`, `amount`, `comment`) VALUES
-- 29164 Perfecting Your Howl: retail = use the Fang of the Wolf on 10 invader corpses in the Regrowth; here the kill counts.
(52794, 29164, 52819, 1, '29164 Perfecting Your Howl: Brimstone Destroyer killed (APPROX)'),
(52795, 29164, 52819, 1, '29164 Perfecting Your Howl: Brimstone Hound killed (APPROX)'),
(52816, 29164, 52819, 1, '29164 Perfecting Your Howl: Charred Invader killed (APPROX)'),
(52791, 29164, 52819, 1, '29164 Perfecting Your Howl: Charred Flamewaker killed (APPROX)'),
-- 29192 The Wardens are Watching: retail = weaken a Druid of the Flame and lure it into the Shadow Warden's trap.
(54343, 29192, 52815, 1, '29192 The Wardens are Watching: Druid of the Flame killed = captured (APPROX)'),
(52871, 29192, 52815, 1, '29192 The Wardens are Watching: Druid of the Flame killed = captured (APPROX)'),
(52872, 29192, 52815, 1, '29192 The Wardens are Watching: Druid of the Flame killed = captured (APPROX)'),
-- 29297 Bye Bye Burdy: retail = kill 3 Druids of the Flame while in Fire Crow form (Burd Sticker).
(54343, 29297, 53251, 1, '29297 Bye Bye Burdy: Druid of the Flame killed (APPROX, no Fire Crow form)'),
(52871, 29297, 53251, 1, '29297 Bye Bye Burdy: Druid of the Flame killed (APPROX, no Fire Crow form)'),
(52872, 29297, 53251, 1, '29297 Bye Bye Burdy: Druid of the Flame killed (APPROX, no Fire Crow form)'),
-- 29299 Some Like It Hot: retail = Emberspit Scorpions leave Ember Pools, the Crimson Lasher drinks from 6.
(53240, 29299, 53263, 1, '29299 Some Like It Hot: Emberspit Scorpion killed = an Ember Pool drunk (APPROX)');

-- Story steps of the Molten Front whose credit came from a scripted event (portal scene, escort, druid assault). APPROX:
-- reaching the place with the quest taken gives the credit (arpg_quest_area_credit, AreaTable ids on map 861).
DELETE FROM `arpg_quest_area_credit` WHERE `quest_id` IN (29201, 29216, 29249, 29205, 29206, 29210);
INSERT INTO `arpg_quest_area_credit` (`area_id`, `quest_id`, `credit_entry`, `comment`) VALUES
(5738, 29201, 53370, '29201 Through the Gates of Hell: reach Malfurion''s Breach = foothold secured (APPROX)'),
(5738, 29216, 53370, '29216 Malfurion''s Breach: reach Malfurion''s Breach = foothold secured (APPROX)'),
(5738, 29249, 53084, '29249 Planting Season: at Malfurion''s Breach = acorn planted (APPROX)'),
(5742, 29205, 53012, '29205 The Forlorn Spire: reach the Forlorn Spire = assault done (APPROX)'),
(5746, 29206, 53218, '29206 Into the Fire: reach the Molten Flow = Furnace secured (APPROX)'),
(5741, 29210, 53886, '29210 Enduring the Heat: reach the Igneous Depths (the 8 runes stay)');
