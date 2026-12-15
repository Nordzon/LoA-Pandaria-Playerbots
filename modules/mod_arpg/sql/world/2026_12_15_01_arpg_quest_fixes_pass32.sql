-- Quest pass 32 (owner 2026-12-15, Searing Gorge): 27983 Lunk's Adventure: Cranky Little Dwarfs - "Weaken 7 Dark Iron
-- Steamsmiths so Lunk can help them fall asleep" (credit 47381). Same broken pattern as pass 31's spiders: at 50% the
-- Steamsmith (5840) tried to seat Lunk on itself as a vehicle, but Lunk (47333, spell_area 88292) is the player's personal
-- summon the creature's script cannot find - nothing happened, no credit. Lunk was also Defensive, so he joined every fight.
-- Owner design: a hit from a player with the quest cannot take a Steamsmith below 20%; at 20% it stops fighting, the
-- player's own Lunk runs in and strikes once, the dwarf falls asleep, credit (player + group in 40 yd), then it despawns.
-- No quest = normal fight to the death. Lunk is passive (attacks nothing). Code: World/QuestCredit.cpp, table
-- arpg_quest_weaken (reusable: creature entry -> quest, floor %, follower, credit). Idempotent.
CREATE TABLE IF NOT EXISTS `arpg_quest_weaken` (
  `creature_entry` INT UNSIGNED NOT NULL,
  `quest_id`       INT UNSIGNED NOT NULL,
  `floor_pct`      FLOAT NOT NULL DEFAULT 20,
  `helper_entry`   INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the player''s follower that finishes it (0 = none: credit at once)',
  `credit_entry`   INT UNSIGNED NOT NULL,
  `helper_emote`   INT UNSIGNED NOT NULL DEFAULT 36 COMMENT 'Emotes.dbc one-shot the follower plays (36 = attack 1H)',
  `sleep_ms`       INT UNSIGNED NOT NULL DEFAULT 4000 COMMENT 'it lies asleep this long, then despawns (normal respawn)',
  `comment`        VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg: weaken a creature, the quest follower finishes it (quest pass 32)';
REPLACE INTO `arpg_quest_weaken` (`creature_entry`, `quest_id`, `floor_pct`, `helper_entry`, `credit_entry`, `helper_emote`, `sleep_ms`, `comment`) VALUES
(5840, 27983, 20, 47333, 47381, 36, 4000, 'pass 32: Dark Iron Steamsmith, Lunk puts it to sleep');

-- The vehicle chain (50%: set home, seat Lunk, on boarding immune + evade, on leaving say + despawn) never worked: removed.
-- Kept: 0 (on death summon spell, stock), 8 (corpse removed - flags), 9 (Steam Jet).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 5840 AND `source_type` = 0 AND `id` IN (1, 2, 3, 4, 5, 6, 7);

-- Lunk (Cranky Little Dwarfs follower): passive instead of defensive - he fights nothing.
UPDATE `smart_scripts` SET `action_param1` = 0, `comment` = 'Lunk - On Summon - State Passive (ARPG pass 32: was Defensive)'
WHERE `entryorguid` = 47333 AND `source_type` = 0 AND `id` = 1;
-- Spider Rider's Lunk (47281) too (owner 2026-12-15: "Lunk should not be attacking anything else").
UPDATE `smart_scripts` SET `action_param1` = 0, `comment` = 'Lunk - On Summon - State Passive (ARPG pass 32: was Defensive)'
WHERE `entryorguid` = 47281 AND `source_type` = 0 AND `id` = 1;
