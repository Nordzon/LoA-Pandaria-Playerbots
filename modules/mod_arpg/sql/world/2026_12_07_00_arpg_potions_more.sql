-- Every healing / mana potion that monsters drop works the same way (owner 2026-12-07: "do we even have flat health
-- potions anymore?" - yes: the later ones still healed a flat amount). The five still dropping (creature_loot_template)
-- become ARPG potions: 25% of maximum health / of the resource. Tier 0 = only from their stock drops (our own drop rolls
-- pick tier 1+). Same item setup as 2026_11_22_10. Idempotent.
REPLACE INTO `arpg_potion` (`item_id`, `kind`, `tier`, `pct`) VALUES
(4596,  0, 0, 25),   -- Discolored Healing Potion
(22829, 0, 0, 25),   -- Super Healing Potion
(33447, 0, 0, 25),   -- Runic Healing Potion
(22832, 1, 0, 25),   -- Super Mana Potion
(33448, 1, 0, 25);   -- Runic Mana Potion

UPDATE `item_template` SET `stackable` = 999, `RequiredLevel` = 1, `spellcooldown_1` = 0, `spellcategory_1` = 4,
       `spellcategorycooldown_1` = 10000
WHERE `entry` IN (4596, 22829, 33447, 22832, 33448);

DELETE FROM `hotfix_data` WHERE `type` = 2442913102 AND `entry` IN (4596, 22829, 33447, 22832, 33448);
INSERT INTO `hotfix_data` (`entry`, `type`, `hotfixDate`) VALUES
(4596, 2442913102, '2026-12-07 10:30:00'), (22829, 2442913102, '2026-12-07 10:30:00'), (33447, 2442913102, '2026-12-07 10:30:00'),
(22832, 2442913102, '2026-12-07 10:30:00'), (33448, 2442913102, '2026-12-07 10:30:00');

DELETE FROM `item_script_names` WHERE `Id` IN (4596, 22829, 33447, 22832, 33448);
INSERT INTO `item_script_names` (`Id`, `ScriptName`) VALUES
(4596, 'arpg_potion'), (22829, 'arpg_potion'), (33447, 'arpg_potion'), (22832, 'arpg_potion'), (33448, 'arpg_potion');
