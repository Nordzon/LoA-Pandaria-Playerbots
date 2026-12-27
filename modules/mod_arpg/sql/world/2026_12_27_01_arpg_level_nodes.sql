-- m63-level-nodes (owner 2026-12-27): herb / ore nodes, leather and cloth of the players' level in upscaled zones.
-- arpg_level_node: a spot whose own node is listed here may turn into a node of the highest min_level <= the players' level (capped
-- by the zone). kind 1 = herb, 2 = ore. weight = how often this node is picked in its tier; 0 = is only replaced, never picked.
-- Not listed = never touched (quest objects, Black Lotus, Dark Iron, water herbs, Golden Lotus ...).
CREATE TABLE IF NOT EXISTS `arpg_level_node` (
  `entry`     INT UNSIGNED      NOT NULL,
  `kind`      TINYINT UNSIGNED  NOT NULL,
  `min_level` TINYINT UNSIGNED  NOT NULL,
  `weight`    SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `note`      VARCHAR(60)       NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
REPLACE INTO `arpg_level_node` (`entry`, `kind`, `min_level`, `weight`, `note`) VALUES
-- ore
(1731, 2, 1, 100, 'Copper Vein'), (2055, 2, 1, 0, 'Copper Vein'), (181248, 2, 1, 0, 'Copper Vein'),
(1732, 2, 20, 85, 'Tin Vein'), (2054, 2, 20, 0, 'Tin Vein'), (103711, 2, 20, 0, 'Tin Vein'), (181249, 2, 20, 0, 'Tin Vein'),
(1733, 2, 20, 15, 'Silver Vein'), (73940, 2, 20, 0, 'Ooze Covered Silver Vein'),
(1735, 2, 30, 85, 'Iron Deposit'), (1734, 2, 30, 15, 'Gold Vein'), (181109, 2, 30, 0, 'Gold Vein'), (73941, 2, 30, 0, 'Ooze Covered Gold Vein'),
(2040, 2, 40, 85, 'Mithril Deposit'), (176645, 2, 40, 0, 'Mithril Deposit'), (123310, 2, 40, 0, 'Ooze Covered Mithril Deposit'),
(2047, 2, 40, 15, 'Truesilver Deposit'), (181108, 2, 40, 0, 'Truesilver Deposit'), (123309, 2, 40, 0, 'Ooze Covered Truesilver Deposit'),
(324, 2, 50, 60, 'Small Thorium Vein'), (150082, 2, 50, 0, 'Small Thorium Vein'), (176643, 2, 50, 0, 'Small Thorium Vein'),
(123848, 2, 50, 0, 'Ooze Covered Thorium Vein'), (175404, 2, 50, 40, 'Rich Thorium Vein'), (177388, 2, 50, 0, 'Ooze Covered Rich Thorium Vein'),
(181555, 2, 60, 100, 'Fel Iron Deposit'),
(181556, 2, 65, 70, 'Adamantite Deposit'), (181569, 2, 65, 25, 'Rich Adamantite Deposit'), (181570, 2, 65, 0, 'Rich Adamantite Deposit'),
(181557, 2, 65, 5, 'Khorium Vein'),
(189978, 2, 68, 70, 'Cobalt Deposit'), (189979, 2, 68, 30, 'Rich Cobalt Deposit'),
(189980, 2, 73, 65, 'Saronite Deposit'), (189981, 2, 73, 28, 'Rich Saronite Deposit'), (191133, 2, 73, 7, 'Titanium Vein'),
(202736, 2, 80, 75, 'Obsidium Deposit'), (202739, 2, 80, 25, 'Rich Obsidium Deposit'),
(202738, 2, 83, 65, 'Elementium Vein'), (202741, 2, 83, 25, 'Rich Elementium Vein'), (202737, 2, 83, 10, 'Pyrite Deposit'),
(202740, 2, 83, 0, 'Rich Pyrite Deposit'),
(209311, 2, 85, 65, 'Ghost Iron Deposit'), (209328, 2, 85, 28, 'Rich Ghost Iron Deposit'), (209313, 2, 85, 7, 'Trillium Vein'),
-- herbs
(1617, 1, 1, 40, 'Silverleaf'), (3725, 1, 1, 0, 'Silverleaf'), (1618, 1, 1, 40, 'Peacebloom'), (3724, 1, 1, 0, 'Peacebloom'),
(1619, 1, 1, 20, 'Earthroot'), (3726, 1, 1, 0, 'Earthroot'),
(1620, 1, 15, 35, 'Mageroyal'), (3727, 1, 15, 0, 'Mageroyal'), (1621, 1, 15, 35, 'Briarthorn'), (3729, 1, 15, 0, 'Briarthorn'),
(1622, 1, 15, 30, 'Bruiseweed'), (3730, 1, 15, 0, 'Bruiseweed'),
(1624, 1, 25, 60, 'Kingsblood'), (1623, 1, 25, 40, 'Wild Steelbloom'), (2041, 1, 25, 0, 'Liferoot'), (1628, 1, 25, 0, 'Grave Moss'),
(2046, 1, 35, 35, 'Goldthorn'), (2042, 1, 35, 30, 'Fadeleaf'), (2043, 1, 35, 35, 'Khadgar''s Whisker'), (2044, 1, 35, 0, 'Dragon''s Teeth'),
(142142, 1, 45, 45, 'Sungrass'), (176636, 1, 45, 0, 'Sungrass'), (142145, 1, 45, 25, 'Gromsblood'), (176637, 1, 45, 0, 'Gromsblood'),
(142143, 1, 45, 15, 'Blindweed'), (183046, 1, 45, 0, 'Blindweed'), (2866, 1, 45, 15, 'Firebloom'), (142140, 1, 45, 0, 'Purple Lotus'),
(142141, 1, 45, 0, 'Arthas'' Tears'), (176642, 1, 45, 0, 'Arthas'' Tears'), (142144, 1, 45, 0, 'Ghost Mushroom'),
(176583, 1, 52, 30, 'Golden Sansam'), (176638, 1, 52, 0, 'Golden Sansam'), (176584, 1, 52, 30, 'Dreamfoil'), (176639, 1, 52, 0, 'Dreamfoil'),
(176586, 1, 52, 20, 'Mountain Silversage'), (176640, 1, 52, 0, 'Mountain Silversage'), (176587, 1, 52, 20, 'Sorrowmoss'),
(176641, 1, 52, 0, 'Sorrowmoss'), (176588, 1, 52, 0, 'Icecap'),
(181270, 1, 60, 60, 'Felweed'), (183044, 1, 60, 0, 'Felweed'), (181271, 1, 60, 40, 'Dreaming Glory'), (183045, 1, 60, 0, 'Dreaming Glory'),
(181277, 1, 65, 40, 'Terocone'), (183043, 1, 65, 35, 'Ragveil'), (181279, 1, 65, 25, 'Netherbloom'), (181280, 1, 65, 0, 'Nightmare Vine'),
(181281, 1, 65, 0, 'Mana Thistle'),
(189973, 1, 68, 50, 'Goldclover'), (190169, 1, 68, 30, 'Tiger Lily'), (190170, 1, 68, 20, 'Talandra''s Rose'),
(190171, 1, 73, 40, 'Lichbloom'), (190172, 1, 73, 40, 'Icethorn'), (191019, 1, 73, 20, 'Adder''s Tongue'),
(202747, 1, 80, 60, 'Cinderbloom'), (202748, 1, 80, 40, 'Stormvine'),
(202750, 1, 83, 50, 'Heartblossom'), (202752, 1, 83, 50, 'Whiptail'), (202751, 1, 83, 0, 'Twilight Jasmine'),
(209349, 1, 85, 55, 'Green Tea Leaf'), (209353, 1, 85, 20, 'Rain Poppy'), (209350, 1, 85, 15, 'Silkweed'), (209351, 1, 85, 10, 'Snow Lily');

-- arpg_level_material: leather (kind 1) and cloth (kind 2) of a scaled open-world monster become the is_target item of the highest
-- min_level <= the monster's level. is_target 0 = is only replaced.
CREATE TABLE IF NOT EXISTS `arpg_level_material` (
  `item_id`   INT UNSIGNED     NOT NULL,
  `kind`      TINYINT UNSIGNED NOT NULL,
  `min_level` TINYINT UNSIGNED NOT NULL,
  `is_target` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `note`      VARCHAR(60)      NOT NULL DEFAULT '',
  PRIMARY KEY (`item_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
REPLACE INTO `arpg_level_material` (`item_id`, `kind`, `min_level`, `is_target`, `note`) VALUES
(2934, 1, 1, 0, 'Ruined Leather Scraps'), (2318, 1, 1, 1, 'Light Leather'), (783, 1, 1, 0, 'Light Hide'),
(2319, 1, 20, 1, 'Medium Leather'), (4232, 1, 20, 0, 'Medium Hide'), (4234, 1, 30, 1, 'Heavy Leather'), (4235, 1, 30, 0, 'Heavy Hide'),
(4304, 1, 40, 1, 'Thick Leather'), (8169, 1, 40, 0, 'Thick Hide'), (8170, 1, 50, 1, 'Rugged Leather'), (8171, 1, 50, 0, 'Rugged Hide'),
(21887, 1, 60, 1, 'Knothide Leather'), (25649, 1, 60, 0, 'Knothide Leather Scraps'), (33568, 1, 68, 1, 'Borean Leather'),
(33567, 1, 68, 0, 'Borean Leather Scraps'), (52976, 1, 80, 1, 'Savage Leather'), (72120, 1, 85, 1, 'Exotic Leather'),
(2589, 2, 1, 1, 'Linen Cloth'), (2592, 2, 15, 1, 'Wool Cloth'), (4306, 2, 25, 1, 'Silk Cloth'), (4338, 2, 40, 1, 'Mageweave Cloth'),
(14047, 2, 50, 1, 'Runecloth'), (21877, 2, 60, 1, 'Netherweave Cloth'), (33470, 2, 68, 1, 'Frostweave Cloth'),
(53010, 2, 80, 1, 'Embersilk Cloth'), (72988, 2, 85, 1, 'Windwool Cloth');

DELETE FROM `arpg_test_spot` WHERE `name` = 'plaguelands-nodes';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('plaguelands-nodes', 0, 1949.07, -3380.78, 104.5, 0, 'Eastern Plaguelands (zone 139, 41-60): 16 herb / ore spots within 100 yd (m63)');
