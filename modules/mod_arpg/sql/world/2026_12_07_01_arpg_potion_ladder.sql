-- Potion ladder (owner 2026-12-07, option 2: "scale as suggested"): higher alchemy potions heal / restore more, so levelling
-- Alchemy pays off; monster drops stay the low tiers (our drop rolls pick tier 1+ = the plain Healing / Mana Potion).
-- Healing and mana alike: Minor 20, Lesser 22, plain 25, Greater 28, Superior 30, Major 32, Super 35, Runic 36,
-- Mythical (Cataclysm) 38, Master (Pandaria) 40 %. Rejuvenation 20 and Restorative 100 unchanged. Idempotent.
REPLACE INTO `arpg_potion` (`item_id`, `kind`, `tier`, `pct`) VALUES
(118, 0, 0, 20), (858, 0, 0, 22), (4596, 0, 0, 22), (929, 0, 1, 25), (1710, 0, 0, 28), (3928, 0, 0, 30), (13446, 0, 0, 32),
(22829, 0, 0, 35), (33447, 0, 0, 36), (41166, 0, 0, 36), (57191, 0, 0, 38), (76097, 0, 0, 40),
(2455, 1, 0, 20), (3385, 1, 0, 22), (3827, 1, 1, 25), (6149, 1, 0, 28), (13443, 1, 0, 30), (13444, 1, 0, 32),
(22832, 1, 0, 35), (33448, 1, 0, 36), (42545, 1, 0, 36), (57192, 1, 0, 38), (76098, 1, 0, 40);

-- The new ones get the same item setup as the others (2026_11_22_10): stacks, any level, the shared 10 s cooldown, our script.
UPDATE `item_template` SET `stackable` = 999, `RequiredLevel` = 1, `spellcooldown_1` = 0, `spellcategory_1` = 4,
       `spellcategorycooldown_1` = 10000
WHERE `entry` IN (41166, 42545, 57191, 57192, 76097, 76098);
DELETE FROM `hotfix_data` WHERE `type` = 2442913102 AND `entry` IN (41166, 42545, 57191, 57192, 76097, 76098);
INSERT INTO `hotfix_data` (`entry`, `type`, `hotfixDate`) VALUES
(41166, 2442913102, '2026-12-07 11:15:00'), (42545, 2442913102, '2026-12-07 11:15:00'), (57191, 2442913102, '2026-12-07 11:15:00'),
(57192, 2442913102, '2026-12-07 11:15:00'), (76097, 2442913102, '2026-12-07 11:15:00'), (76098, 2442913102, '2026-12-07 11:15:00');
DELETE FROM `item_script_names` WHERE `Id` IN (41166, 42545, 57191, 57192, 76097, 76098);
INSERT INTO `item_script_names` (`Id`, `ScriptName`) VALUES
(41166, 'arpg_potion'), (42545, 'arpg_potion'), (57191, 'arpg_potion'), (57192, 'arpg_potion'), (76097, 'arpg_potion'), (76098, 'arpg_potion');
