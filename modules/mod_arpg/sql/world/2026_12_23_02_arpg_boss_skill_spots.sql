-- m42-boss-skills: test spots for GM 98 (2 yd from two Wailing Caverns bosses; Skum has no other monsters near).
DELETE FROM `arpg_test_spot` WHERE `name` IN ('wc-skum', 'wc-anacondra');
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('wc-skum', 43, -229.98, -15.31, -105.06, 3.14, 'm42: Skum 3674, soft melee boss (damage multiplier 2.2)'),
('wc-anacondra', 43, -53.26, 274.7, -92.26, 3.14, 'm42: Lady Anacondra 3671, caster boss (bolt 20295)');
