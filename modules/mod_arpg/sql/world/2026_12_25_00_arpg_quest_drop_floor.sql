-- mod_arpg m46-quest-drop-floor (owner 2026-12-25: "Increase the quest item drop rates ... Min 30% seems good"):
-- quest-only drops (negative chance) of creatures, objects, containers and pickpocketing drop at least @floor %.
-- Left alone: rows under @noise % (stray drops on unrelated creatures, e.g. Tender Boar Meat on a Bandit 0.01%), grouped rows
-- (the three Books of Runes already share 75%), references, gems (class 3) and archaeology keystones (class 7, green or better).
-- The stock chance is kept in arpg_quest_drop_floor (first run only), so re-running is safe. Undo, per table:
--   UPDATE creature_loot_template l JOIN arpg_quest_drop_floor f ON f.src = 'creature' AND f.entry = l.entry AND f.item = l.item
--   AND f.lootmode = l.lootmode + 0 SET l.ChanceOrQuestChance = f.stock_chance;
SET @floor := 30;
SET @noise := 1;

CREATE TABLE IF NOT EXISTS `arpg_quest_drop_floor` (
  `src`          VARCHAR(16) NOT NULL COMMENT '<src>_loot_template',
  `entry`        INT UNSIGNED NOT NULL,
  `item`         INT NOT NULL,
  `lootmode`     INT UNSIGNED NOT NULL,
  `stock_chance` FLOAT NOT NULL COMMENT 'chance before the floor (negative = quest only)',
  PRIMARY KEY (`src`, `entry`, `item`, `lootmode`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT IGNORE INTO `arpg_quest_drop_floor` (`src`, `entry`, `item`, `lootmode`, `stock_chance`)
SELECT 'creature', l.`entry`, l.`item`, l.`lootmode` + 0, l.`ChanceOrQuestChance`
FROM `creature_loot_template` l JOIN `item_template` i ON i.`entry` = l.`item`
WHERE l.`ChanceOrQuestChance` <= -@noise AND l.`ChanceOrQuestChance` > -@floor AND l.`groupid` = 0 AND l.`mincountOrRef` > 0
  AND i.`class` <> 3 AND NOT (i.`class` = 7 AND i.`Quality` >= 2);
UPDATE `creature_loot_template` l JOIN `arpg_quest_drop_floor` f
  ON f.`src` = 'creature' AND f.`entry` = l.`entry` AND f.`item` = l.`item` AND f.`lootmode` = l.`lootmode` + 0
SET l.`ChanceOrQuestChance` = -GREATEST(-f.`stock_chance`, @floor);
INSERT IGNORE INTO `arpg_quest_drop_floor` (`src`, `entry`, `item`, `lootmode`, `stock_chance`)
SELECT 'gameobject', l.`entry`, l.`item`, l.`lootmode` + 0, l.`ChanceOrQuestChance`
FROM `gameobject_loot_template` l JOIN `item_template` i ON i.`entry` = l.`item`
WHERE l.`ChanceOrQuestChance` <= -@noise AND l.`ChanceOrQuestChance` > -@floor AND l.`groupid` = 0 AND l.`mincountOrRef` > 0
  AND i.`class` <> 3 AND NOT (i.`class` = 7 AND i.`Quality` >= 2);
UPDATE `gameobject_loot_template` l JOIN `arpg_quest_drop_floor` f
  ON f.`src` = 'gameobject' AND f.`entry` = l.`entry` AND f.`item` = l.`item` AND f.`lootmode` = l.`lootmode` + 0
SET l.`ChanceOrQuestChance` = -GREATEST(-f.`stock_chance`, @floor);
INSERT IGNORE INTO `arpg_quest_drop_floor` (`src`, `entry`, `item`, `lootmode`, `stock_chance`)
SELECT 'item', l.`entry`, l.`item`, l.`lootmode` + 0, l.`ChanceOrQuestChance`
FROM `item_loot_template` l JOIN `item_template` i ON i.`entry` = l.`item`
WHERE l.`ChanceOrQuestChance` <= -@noise AND l.`ChanceOrQuestChance` > -@floor AND l.`groupid` = 0 AND l.`mincountOrRef` > 0
  AND i.`class` <> 3 AND NOT (i.`class` = 7 AND i.`Quality` >= 2);
UPDATE `item_loot_template` l JOIN `arpg_quest_drop_floor` f
  ON f.`src` = 'item' AND f.`entry` = l.`entry` AND f.`item` = l.`item` AND f.`lootmode` = l.`lootmode` + 0
SET l.`ChanceOrQuestChance` = -GREATEST(-f.`stock_chance`, @floor);
INSERT IGNORE INTO `arpg_quest_drop_floor` (`src`, `entry`, `item`, `lootmode`, `stock_chance`)
SELECT 'pickpocketing', l.`entry`, l.`item`, l.`lootmode` + 0, l.`ChanceOrQuestChance`
FROM `pickpocketing_loot_template` l JOIN `item_template` i ON i.`entry` = l.`item`
WHERE l.`ChanceOrQuestChance` <= -@noise AND l.`ChanceOrQuestChance` > -@floor AND l.`groupid` = 0 AND l.`mincountOrRef` > 0
  AND i.`class` <> 3 AND NOT (i.`class` = 7 AND i.`Quality` >= 2);
UPDATE `pickpocketing_loot_template` l JOIN `arpg_quest_drop_floor` f
  ON f.`src` = 'pickpocketing' AND f.`entry` = l.`entry` AND f.`item` = l.`item` AND f.`lootmode` = l.`lootmode` + 0
SET l.`ChanceOrQuestChance` = -GREATEST(-f.`stock_chance`, @floor);
