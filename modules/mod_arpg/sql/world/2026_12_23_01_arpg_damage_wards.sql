-- m41-damage-wards (owner 2026-12-23): "up to 10% on shields, up to 5% on rings and necks" holds for the Ascended tiers too:
-- T6-T8 always roll the maximum (explicit rows win over "T5 x value_pct"). T1-T5: 2026_11_22_02_arpg_affix.sql. Idempotent.
DELETE FROM `arpg_affix_tier` WHERE `tier` >= 6 AND `affix_id` IN (91, 92, 93, 94);
INSERT INTO `arpg_affix_tier` VALUES
(91, 6, 90, 1000, 1000), (91, 7, 90, 1000, 1000), (91, 8, 90, 1000, 1000),
(92, 6, 90, 1000, 1000), (92, 7, 90, 1000, 1000), (92, 8, 90, 1000, 1000),
(93, 6, 90, 500, 500), (93, 7, 90, 500, 500), (93, 8, 90, 500, 500),
(94, 6, 90, 500, 500), (94, 7, 90, 500, 500), (94, 8, 90, 500, 500);
