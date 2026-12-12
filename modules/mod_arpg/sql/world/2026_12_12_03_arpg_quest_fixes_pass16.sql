-- ARPG quest pass 16 (2026-12-12, unattended): quest NPCs that cannot be talked to, and a missing hand-in. Idempotent.
-- Found by comparing every spawned quest giver / ender's template faction with TrinityCore's (TDB 12.1 creature_template):
-- these are hostile monsters here (14 / 16 / 90) but friendly there, so the player cannot open their quests.
-- Not touched: dungeon bosses whose scripts switch faction (Master Snowdrift, Taran Zhu).
UPDATE creature_template SET faction = 1602 WHERE entry = 68370 AND faction = 14;              -- Lor'themar Theron (32378, 32379, 32384 Ruins of Korune)
UPDATE creature_template SET faction = 35   WHERE entry IN (68462, 68463, 68464, 68465) AND faction = 14; -- Pandaren Spirit pet tamers (32434, 32439, 32441)
UPDATE creature_template SET faction = 35   WHERE entry = 70398 AND faction = 14;              -- Ben of the Booming Voice (32685)
UPDATE creature_template SET faction = 35   WHERE entry = 70552 AND faction = 14;              -- Scout Captain Daelin (32587)
UPDATE creature_template SET faction = 35   WHERE entry = 73136 AND faction = 14;              -- Lorewalker Cho, Timeless Isle
UPDATE creature_template SET faction = 2266 WHERE entry = 11858 AND faction = 16;              -- Grundig Darkcloud (25847, 25848, 25851 Stonetalon)
UPDATE creature_template SET faction = 1434 WHERE entry = 9516  AND faction = 90;              -- Lord Banehollow (hand-in)
-- Card Trader Leila 70752 (Brawler's Guild, Horde, 11 quests): hostile and without the script her Alliance twin Ami 70751 has.
UPDATE creature_template SET faction = 84, npcflag = 131, ScriptName = 'npc_brawlers_guild_card_traider' WHERE entry = 70752;

-- 32248 A Little Patience (Pandaren Campaign, Alliance): no hand-in listed; TDB: King Varian Wrynn 69026 (spawned here).
DELETE FROM creature_questender WHERE quest = 32248;
INSERT INTO creature_questender (id, quest) VALUES (69026, 32248);
UPDATE creature_template SET npcflag = npcflag | 2 WHERE entry = 69026;

-- Kill targets that were friendly (faction 35) here but hostile in TDB, so they could not be attacked:
UPDATE creature_template SET faction = 2550 WHERE entry = 66788 AND faction = 35;          -- Sra'thik Subjugate x50 (31609 The Wrath of Shek'zeer; 31211 kill credit)
UPDATE creature_template SET faction = 14   WHERE entry IN (58014, 58017) AND faction = 35; -- Eddy, Fizzy Yellow Alemental (30078 Cleaning House)
UPDATE creature_template SET faction = 14   WHERE entry = 60483 AND faction = 35;          -- Osul Treelauncher x4 (30991 Do a Barrel Roll!)

-- Pass 7 spawned Seer Olum (10944 The Secret Compromised) in Serpentshrine Cavern with spawnMask 1; that raid map only
-- loads difficulty mask 16 (DBErrors.log "wrong spawn mask"), so he never appeared. Same mask as the other 162 SSC spawns.
UPDATE creature SET spawnMask = 16 WHERE guid = 9200134 AND map = 548;
