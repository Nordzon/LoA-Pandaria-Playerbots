-- mod_arpg: gathering nodes respawn fast (owner 2026-11-28: "I want resources to respawn VERY fast" -> 30 seconds).
-- Herbs and ore veins (by name: the GatherMate2 node list, sql/tools/gathermate2_node_ids.json) and every fishing pool
-- (gameobject type 25) respawn after arpg_node_respawn.seconds. Pools stay: the next node of a pool still appears at a
-- random spot of that pool. Stock timers are kept in arpg_node_respawn_stock (first run), so re-running is safe and it can
-- be undone: UPDATE gameobject g JOIN arpg_node_respawn_stock s ON s.guid = g.guid SET g.spawntimesecs = s.stock_secs;
-- Takes effect at server start (spawn data is read once).
CREATE TABLE IF NOT EXISTS `arpg_node_respawn` (
  `id` TINYINT UNSIGNED NOT NULL DEFAULT 1, `seconds` INT UNSIGNED NOT NULL COMMENT 'respawn time of gathering nodes',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT IGNORE INTO `arpg_node_respawn` (`id`, `seconds`) VALUES (1, 30);
CREATE TABLE IF NOT EXISTS `arpg_node_respawn_stock` (
  `guid` INT UNSIGNED NOT NULL, `stock_secs` INT NOT NULL, PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT IGNORE INTO `arpg_node_respawn_stock` (`guid`, `stock_secs`)
SELECT g.`guid`, g.`spawntimesecs` FROM `gameobject` g JOIN `gameobject_template` t ON t.`entry` = g.`id`
WHERE g.`spawntimesecs` > 0 AND (t.`type` = 25 OR (t.`type` = 3 AND t.`name` IN ('Adamantite Deposit', 'Adder''s Tongue', 'Ancient Lichen', 'Arthas'' Tears', 'Azshara''s Veil', 'Black Lotus', 'Blindweed', 'Bloodthistle', 'Briarthorn', 'Bruiseweed', 'Cinderbloom', 'Cobalt Deposit', 'Copper Vein', 'Dark Iron Deposit', 'Dragon''s Teeth', 'Dreamfoil', 'Dreaming Glory', 'Earthroot', 'Elementium Vein', 'Fadeleaf', 'Fel Iron Deposit', 'Felweed', 'Firebloom', 'Firethorn', 'Flame Cap', 'Fool''s Cap', 'Frost Lotus', 'Frozen Herb', 'Ghost Iron Deposit', 'Ghost Mushroom', 'Gold Vein', 'Goldclover', 'Golden Lotus', 'Golden Sansam', 'Goldthorn', 'Grave Moss', 'Green Tea Leaf', 'Gromsblood', 'Heartblossom', 'Icecap', 'Icethorn', 'Incendicite Mineral Vein', 'Indurium Mineral Vein', 'Iron Deposit', 'Khadgar''s Whisker', 'Khorium Vein', 'Kingsblood', 'Kyparite Deposit', 'Large Obsidian Chunk', 'Lesser Bloodstone Deposit', 'Lichbloom', 'Liferoot', 'Mageroyal', 'Mana Thistle', 'Mithril Deposit', 'Mountain Silversage', 'Netherbloom', 'Nethercite Deposit', 'Netherdust Bush', 'Nightmare Vine', 'Obsidium Deposit', 'Ooze Covered Gold Vein', 'Ooze Covered Mithril Deposit', 'Ooze Covered Rich Thorium Vein', 'Ooze Covered Silver Vein', 'Ooze Covered Thorium Vein', 'Ooze Covered Truesilver Deposit', 'Peacebloom', 'Pure Saronite Deposit', 'Purple Lotus', 'Pyrite Deposit', 'Ragveil', 'Rain Poppy', 'Rich Adamantite Deposit', 'Rich Cobalt Deposit', 'Rich Elementium Vein', 'Rich Ghost Iron Deposit', 'Rich Kyparite Deposit', 'Rich Obsidium Deposit', 'Rich Pyrite Deposit', 'Rich Saronite Deposit', 'Rich Thorium Vein', 'Rich Trillium Vein', 'Saronite Deposit', 'Sha-Touched Herb', 'Silkweed', 'Silver Vein', 'Silverleaf', 'Small Obsidian Chunk', 'Small Thorium Vein', 'Snow Lily', 'Sorrowmoss', 'Stormvine', 'Stranglekelp', 'Sungrass', 'Talandra''s Rose', 'Terocone', 'Tiger Lily', 'Tin Vein', 'Titanium Vein', 'Trillium Vein', 'Truesilver Deposit', 'Twilight Jasmine', 'Whiptail', 'Wild Steelbloom')));
UPDATE `gameobject` g JOIN `arpg_node_respawn_stock` s ON s.`guid` = g.`guid`
SET g.`spawntimesecs` = (SELECT `seconds` FROM `arpg_node_respawn` WHERE `id` = 1);
