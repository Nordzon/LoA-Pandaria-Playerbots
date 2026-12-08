-- Spell power % ("of the Magus") as a real stat (owner 2026-12-09: neither % weapon damage nor % spell power showed on the
-- character sheet). The affix total is carried by stock spell 114717 "Spell Power Percent Buff" (one effect: aura 317
-- SPELL_AURA_MOD_SPELL_POWER_PCT), amount = the total %: spell power on the sheet goes up and DoTs benefit too.
-- Weapon damage % needs no row (a weapon damage multiplier like armour %).
INSERT INTO `arpg_affix_effect` (`effect`, `spell_id`) VALUES ('spell_power_pct', 114717)
  ON DUPLICATE KEY UPDATE `spell_id` = VALUES(`spell_id`);
