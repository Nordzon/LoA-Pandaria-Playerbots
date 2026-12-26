-- mod_arpg m52-unique-batch: 20 more Uniques and the class rules (owner 2026-12-26). Idempotent; runs after 2026_11_22_06,
-- which rewrites powers / Uniques 1-6. Numbers can be edited here or live in the tables + `.arpg reload` (tooltips: client patch).
-- arpg_unique_power: trigger 5 on cast, 6 on block, 7 on kill, 8 on potion, 9 ground skill dodged, 10 killing blow; kind 3 bleed,
-- 4 extra strikes, 5 heal jump, 6 corpse burst, 7 cooldown cut (s), 8 cheat death, 9 damage buff, 10 haste buff, 11 pet damage, 12 meteor.
-- arpg_unique_power_extra: duration_ms = buff / slow / bleed / meteor flight; value1 / value2 per power: 8 = strikes; 11 = damage cap in %
-- of Power; 12 = slow spell, slow %; 19, 24, 26 = buff spell, most stacks; 25 = 1: only in front.
-- arpg_unique_rule: weapon_mask = weapon subclasses (bit), 0 = not a weapon; class_mask = classes that get it (bit = class id - 1).
CREATE TABLE IF NOT EXISTS `arpg_unique_power_extra` (`power_id` INT UNSIGNED NOT NULL PRIMARY KEY, `duration_ms` INT UNSIGNED NOT NULL DEFAULT 0,
  `value1` INT UNSIGNED NOT NULL DEFAULT 0, `value2` INT UNSIGNED NOT NULL DEFAULT 0) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Unique powers: extra numbers';
CREATE TABLE IF NOT EXISTS `arpg_unique_rule` (`unique_id` INT UNSIGNED NOT NULL PRIMARY KEY, `weapon_mask` INT UNSIGNED NOT NULL DEFAULT 0,
  `class_mask` INT UNSIGNED NOT NULL DEFAULT 2047) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg Uniques: weapon types and classes';

DELETE FROM `arpg_unique_power` WHERE `id` BETWEEN 7 AND 26;
INSERT INTO `arpg_unique_power` VALUES
(7, 'Night Bolt', 3, 0, 32, 0, 1, 686, 'Every {c}th hit fires a shadow bolt for {m}% of your Power as Shadow damage. (Tier {t})'),
(8, 'Twin Strike', 0, 4, 1, 0, 1, 0, '{c}% chance on hit to strike the target twice more, each for {m}% of the hit. (Tier {t})'),
(9, 'Oathkeeper''s Answer', 2, 0, 2, 8, 10, 0, '{c}% chance when struck to burst with light, dealing {m}% of your Power as Holy damage to enemies within 8 yards. (Tier {t})'),
(10, 'Leaping Light', 1, 5, 2, 30, 2, 0, '{c}% chance when you heal: the heal also jumps to 2 hurt allies for {m}% of its amount. (Tier {t})'),
(11, 'Grave Burst', 7, 6, 32, 8, 10, 0, 'Monsters you kill explode for {m}% of their health as Shadow damage within 8 yards (at most 600% of your Power). (Tier {t})'),
(12, 'Winter''s Verdict', 0, 0, 16, 8, 10, 0, '{c}% chance on hit to burst with frost: {m}% of your Power as Frost damage within 8 yards and 50% slower for 4 sec. (Tier {t})'),
(13, 'Serpent Coil', 3, 0, 8, 8, 10, 0, 'Every {c}th hit lashes the target and enemies within 8 yards for {m}% of your Power as Nature damage. (Tier {t})'),
(14, 'Emberfall', 5, 12, 4, 6, 10, 0, '{c}% chance when you cast a harmful spell to call a meteor: {m}% of your Power as Fire damage within 6 yards. (Tier {t})'),
(15, 'Gale Shot', 3, 0, 1, 10, 5, 0, 'Every {c}th hit is a gale: {m}% of your Power to the target and 4 enemies near it. (Tier {t})'),
(16, 'Soulward', 5, 1, 1, 0, 1, 0, '{c}% chance when you cast a spell in combat to gain a shield worth {m}% of your maximum health. (Tier {t})'),
(17, 'Second Mind', 7, 7, 1, 0, 1, 0, 'Each monster you kill takes {m} sec off your cooldowns. (Tier {t})'),
(18, 'Last Breath', 10, 8, 1, 0, 1, 0, 'A killing blow leaves you at 1 health with a shield worth {m}% of your maximum health. Once every 5 min. (Tier {t})'),
(19, 'Near Miss', 9, 9, 1, 0, 1, 0, 'Leave a marked ground skill before it lands: {m}% more damage for 6 sec. (Tier {t})'),
(20, 'Ember Burst', 2, 0, 4, 8, 10, 0, '{c}% chance when struck to burst with embers: {m}% of your Power as Fire damage within 8 yards. (Tier {t})'),
(21, 'Red Thorn', 3, 3, 1, 0, 1, 0, 'Every {c}th hit makes the target bleed for {m}% of your Power over 6 sec. (Tier {t})'),
(22, 'Pack Lord', 4, 11, 1, 0, 1, 0, 'Your pets, demons and guardians deal {m}% more damage. (Tier {t})'),
(23, 'Brewer''s Guard', 8, 1, 1, 0, 1, 0, 'Potions drunk in combat also give a shield worth {m}% of your maximum health. (Tier {t})'),
(24, 'Long Hunt', 7, 9, 1, 0, 1, 0, 'Each kill gives {m}% more damage for 15 sec, up to 5 times. (Tier {t})'),
(25, 'Black Ox Wall', 6, 0, 1, 8, 10, 0, '{c}% chance on block: a shockwave deals {m}% of your Power to enemies in front of you within 8 yards. (Tier {t})'),
(26, 'Stolen Time', 0, 10, 1, 0, 1, 0, '{c}% chance on hit to gain {m}% attack and casting speed for 6 sec, at most every 20 sec. (Tier {t})');

DELETE FROM `arpg_unique_power_tier` WHERE `power_id` BETWEEN 7 AND 26;
INSERT INTO `arpg_unique_power_tier` VALUES
(7,1,7,8,60,90,0),(7,2,6,7,90,130,0),(7,3,6,7,130,170,0),(7,4,5,6,170,210,0),(7,5,5,5,210,260,0),(7,6,4,5,260,300,0),(7,7,4,4,300,340,0),(7,8,3,3,340,400,0),
(8,1,5,6,50,50,1000),(8,2,6,7,50,50,1000),(8,3,7,8,50,50,1000),(8,4,8,10,50,50,1000),(8,5,10,12,50,50,1000),(8,6,11,13,50,50,1000),(8,7,12,14,50,50,1000),(8,8,13,15,50,50,1000),
(9,1,15,20,60,90,3000),(9,2,18,23,90,130,3000),(9,3,20,25,130,170,2500),(9,4,22,28,170,210,2000),(9,5,25,30,210,260,2000),(9,6,25,30,260,300,1500),(9,7,28,32,300,340,1500),(9,8,30,35,340,400,1000),
(10,1,15,20,25,25,2000),(10,2,18,23,30,30,2000),(10,3,20,25,30,30,2000),(10,4,22,28,35,35,2000),(10,5,25,30,40,40,2000),(10,6,25,30,45,45,2000),(10,7,28,32,50,50,2000),(10,8,30,35,55,55,2000),
(11,1,0,0,6,6,0),(11,2,0,0,7,7,0),(11,3,0,0,8,8,0),(11,4,0,0,9,9,0),(11,5,0,0,10,10,0),(11,6,0,0,11,11,0),(11,7,0,0,12,12,0),(11,8,0,0,14,14,0),
(12,1,15,20,60,90,3000),(12,2,18,23,90,130,3000),(12,3,20,25,130,170,2500),(12,4,22,28,170,210,2000),(12,5,25,30,210,260,2000),(12,6,25,30,260,300,1500),(12,7,28,32,300,340,1500),(12,8,30,35,340,400,1000),
(13,1,7,8,40,65,0),(13,2,6,7,65,90,0),(13,3,6,7,90,120,0),(13,4,5,6,120,145,0),(13,5,5,5,145,180,0),(13,6,4,5,180,210,0),(13,7,4,4,210,240,0),(13,8,3,3,240,280,0),
(14,1,15,18,80,120,3000),(14,2,17,20,120,170,3000),(14,3,20,22,170,220,3000),(14,4,22,25,220,270,3000),(14,5,25,28,270,330,3000),(14,6,26,29,330,380,3000),(14,7,28,31,380,430,3000),(14,8,30,33,430,500,3000),
(15,1,7,8,40,65,0),(15,2,6,7,65,90,0),(15,3,6,7,90,120,0),(15,4,5,6,120,145,0),(15,5,5,5,145,180,0),(15,6,4,5,180,210,0),(15,7,4,4,210,240,0),(15,8,3,3,240,280,0),
(16,1,9,10,4,4,3000),(16,2,10,12,6,6,3000),(16,3,12,13,8,8,3000),(16,4,13,15,10,10,3000),(16,5,15,17,12,12,3000),(16,6,16,18,14,14,3000),(16,7,17,19,16,16,3000),(16,8,18,20,18,18,3000),
(17,1,0,0,1,1,0),(17,2,0,0,1,1,0),(17,3,0,0,1,1,0),(17,4,0,0,2,2,0),(17,5,0,0,2,2,0),(17,6,0,0,2,2,0),(17,7,0,0,3,3,0),(17,8,0,0,3,3,0),
(18,1,0,0,15,15,300000),(18,2,0,0,18,18,300000),(18,3,0,0,20,20,300000),(18,4,0,0,22,22,300000),(18,5,0,0,25,25,300000),(18,6,0,0,27,27,300000),(18,7,0,0,29,29,300000),(18,8,0,0,32,32,300000),
(19,1,0,0,8,8,0),(19,2,0,0,10,10,0),(19,3,0,0,12,12,0),(19,4,0,0,14,14,0),(19,5,0,0,15,15,0),(19,6,0,0,17,17,0),(19,7,0,0,19,19,0),(19,8,0,0,22,22,0),
(20,1,15,20,60,90,3000),(20,2,18,23,90,130,3000),(20,3,20,25,130,170,2500),(20,4,22,28,170,210,2000),(20,5,25,30,210,260,2000),(20,6,25,30,260,300,1500),(20,7,28,32,300,340,1500),(20,8,30,35,340,400,1000),
(21,1,7,8,60,90,0),(21,2,6,7,90,130,0),(21,3,6,7,130,170,0),(21,4,5,6,170,210,0),(21,5,5,5,210,260,0),(21,6,4,5,260,300,0),(21,7,4,4,300,340,0),(21,8,3,3,340,400,0),
(22,1,0,0,12,12,0),(22,2,0,0,15,15,0),(22,3,0,0,18,18,0),(22,4,0,0,22,22,0),(22,5,0,0,25,25,0),(22,6,0,0,28,28,0),(22,7,0,0,31,31,0),(22,8,0,0,35,35,0),
(23,1,0,0,8,8,0),(23,2,0,0,11,11,0),(23,3,0,0,14,14,0),(23,4,0,0,17,17,0),(23,5,0,0,20,20,0),(23,6,0,0,23,23,0),(23,7,0,0,26,26,0),(23,8,0,0,30,30,0),
(24,1,0,0,1,1,0),(24,2,0,0,2,2,0),(24,3,0,0,2,2,0),(24,4,0,0,3,3,0),(24,5,0,0,3,3,0),(24,6,0,0,4,4,0),(24,7,0,0,4,4,0),(24,8,0,0,5,5,0),
(25,1,15,20,60,90,3000),(25,2,18,23,90,130,3000),(25,3,20,25,130,170,2500),(25,4,22,28,170,210,2000),(25,5,25,30,210,260,2000),(25,6,25,30,260,300,1500),(25,7,28,32,300,340,1500),(25,8,30,35,340,400,1000),
(26,1,5,6,10,10,20000),(26,2,6,7,13,13,20000),(26,3,7,8,15,15,20000),(26,4,8,10,18,18,20000),(26,5,10,12,20,20,20000),(26,6,11,13,22,22,20000),(26,7,12,14,24,24,20000),(26,8,13,15,27,27,20000);

DELETE FROM `arpg_unique_power_extra`;
INSERT INTO `arpg_unique_power_extra` VALUES
(8,0,2,0), (11,0,600,0), (12,4000,7321,50), (14,1500,0,0), (19,6000,910500,1), (21,6000,0,0), (24,15000,910501,5), (25,0,1,0), (26,6000,910502,1);

DELETE FROM `arpg_unique` WHERE `id` BETWEEN 7 AND 26;
INSERT INTO `arpg_unique` VALUES
(7, 'Nightwhisper', 7, 13, 0, 15, 100, 'dagger: casters, rogues'),
(8, 'Windfang', 8, 13, 0, 15, 100, 'fist weapon'),
(9, 'Oathkeeper''s Answer', 9, 13, 0, 15, 100, 'one-handed sword: tank classes'),
(10, 'Dawnbringer''s Gavel', 10, 13, 0, 15, 100, 'one-handed mace: healers'),
(11, 'Gravedigger', 11, 17, 0, 15, 100, 'two-handed axe'),
(12, 'Winter''s Verdict', 12, 17, 0, 15, 100, 'two-handed sword'),
(13, 'Serpentcoil Glaive', 13, 17, 0, 15, 100, 'polearm'),
(14, 'Emberfall Spire', 14, 17, 0, 15, 100, 'staff: casters (on cast, owner 2026-12-26)'),
(15, 'Galestring', 15, 15, 0, 15, 100, 'bow: hunters'),
(16, 'Soulward Wand', 16, 26, 0, 15, 100, 'wand: cloth casters (on cast, owner 2026-12-26)'),
(17, 'Crown of the Second Mind', 17, 1, 0, 15, 100, 'head, anyone'),
(18, 'Locket of the Last Breath', 18, 2, 0, 15, 100, 'neck, anyone'),
(19, 'Cloak of the Near Miss', 19, 16, 0, 15, 100, 'back, anyone'),
(20, 'Emberscale Raiment', 20, 5, 0, 15, 100, 'chest'),
(21, 'Bindings of the Red Thorn', 21, 9, 0, 15, 100, 'wrists'),
(22, 'Grips of the Pack Lord', 22, 10, 0, 15, 100, 'hands: pet classes'),
(23, 'Brewer''s Girdle', 23, 6, 0, 15, 100, 'waist, anyone'),
(24, 'Legguards of the Long Hunt', 24, 7, 0, 15, 100, 'legs, anyone'),
(25, 'Wall of the Black Ox', 25, 14, 0, 15, 100, 'shield'),
(26, 'Band of Stolen Time', 26, 11, 0, 15, 100, 'ring, anyone (trinkets carry no affixes)');

-- 1-6: the first Uniques follow the class rules too (1 any two-hander, 3 any one-hander, 4 healers' off-hand).
DELETE FROM `arpg_unique_rule`;
INSERT INTO `arpg_unique_rule` VALUES
(1,1378,2047), (2,0,2047), (3,41105,2047), (4,0,1618), (5,0,2047), (6,0,2047), (7,32768,2047), (8,8192,2047), (9,128,547), (10,16,1618), (11,2,2047), (12,256,2047), (13,64,2047), (14,1024,1488), (15,4,4), (16,524288,400), (17,0,2047), (18,0,2047), (19,0,2047), (20,0,2047), (21,0,2047), (22,0,420), (23,0,2047), (24,0,2047), (25,0,67), (26,0,2047);
