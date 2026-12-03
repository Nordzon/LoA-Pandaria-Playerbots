-- m11e-workstations (owner 2026-12-03: "add to the pet menu the different types of forges ... spawn a forge and remove it
-- after some time of it not being used ... any other class that requires workbenches and materials - add them as well, I
-- want to freely craft on the fly"). Idempotent.
--
-- arpg_station: crafting stations the companion sets up next to the player. go_entry must be a spell focus object
-- (gameobject_template type 8); its Data0 is the SpellFocusObject.dbc id recipes ask for. skills = professions that
-- use it (comma list; empty = everyone). Counts from the client data (profession recipes per focus):
--   Anvil 1: Blacksmithing 744, Engineering 201, Jewelcrafting 2 | Cooking Fire 4: Cooking 231 | Forge 3: Mining 31
--   (smelting), Jewelcrafting 1, Engineering 1 | Black Anvil 623: Blacksmithing 20, Engineering 1 | Anvil of the Thunder
--   Forges 1813: Blacksmithing 18 | Alchemy Lab 663: 6 | Icebellow Anvil 1362: 3 | Moonwell 883: 2 (Mooncloth) |
--   Black Forge 543: Smelt Dark Iron, Smoking Heart | Altar of Shadows 1423: Shadowcloth | Ghostly Cooking Fire 1613:
--   Bread of the Dead. Entries are ones spawned in the world (Anvil, Forge, Lab, Moonwell) or the only one there is;
--   the campfire is one without the burn trap most campfires link to.
CREATE TABLE IF NOT EXISTS `arpg_station` (
    `id`       INT UNSIGNED NOT NULL,
    `name`     VARCHAR(64)  NOT NULL,
    `go_entry` INT UNSIGNED NOT NULL,
    `skills`   VARCHAR(64)  NOT NULL DEFAULT '',
    `sort`     INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `arpg_station`;
INSERT INTO `arpg_station` (`id`, `name`, `go_entry`, `skills`, `sort`) VALUES
(1,  'Forge',                         1685,   '186,755,202', 1),
(2,  'Anvil',                         51702,  '164,202,755', 2),
(3,  'Cooking Fire',                  1953,   '',            3),   -- everyone (anyone may cook; also handy as a camp fire)
(4,  'Alchemy Lab',                   191540, '171',         4),
(5,  'Moonwell',                      19260,  '197',         5),
(6,  'Black Forge (Dark Iron)',       174824, '186,333',     6),
(7,  'Black Anvil (Dark Iron)',       174825, '164,202',     7),
(8,  'Icebellow Anvil',               181234, '164',         8),
(9,  'Altar of Shadows',              184738, '197',         9),
(10, 'Anvil of the Thunder Forges',   220079, '164',         10),
(11, 'Ghostly Cooking Fire',          195087, '185',         11);

-- arpg_profession_tool: tools recipes / gathering need (TotemCategory), handed out by the companion when missing.
-- One Runed Copper Rod is enough: in 5.4.8 every rod category has the same mask (any rod satisfies any rod requirement).
CREATE TABLE IF NOT EXISTS `arpg_profession_tool` (
    `skill`   INT UNSIGNED NOT NULL,
    `item_id` INT UNSIGNED NOT NULL,
    `note`    VARCHAR(64)  NOT NULL DEFAULT '',
    PRIMARY KEY (`skill`, `item_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `arpg_profession_tool`;
INSERT INTO `arpg_profession_tool` (`skill`, `item_id`, `note`) VALUES
(164, 5956,  'Blacksmith Hammer (763 Blacksmithing recipes)'),
(202, 5956,  'Blacksmith Hammer (199 Engineering recipes)'),
(202, 6219,  'Arclight Spanner (229)'),
(202, 10498, 'Gyromatic Micro-Adjustor (92)'),
(755, 20815, 'Jeweler''s Kit (865)'),
(773, 39505, 'Virtuoso Inking Set (592)'),
(333, 6218,  'Runed Copper Rod (362)'),
(171, 9149,  'Philosopher''s Stone (67 transmutes)'),
(186, 2901,  'Mining Pick'),
(393, 7005,  'Skinning Knife'),
(356, 6256,  'Fishing Pole');
