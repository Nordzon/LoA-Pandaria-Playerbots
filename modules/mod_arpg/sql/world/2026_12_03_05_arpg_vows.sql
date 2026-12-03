-- m17-vows (owner 2026-12-03): selectable play-style powers with a price. First slice: Glass Cannon, Juggernaut,
-- Bloodbound (catalogue: openspec/changes/m17-vows/proposal.md). Idempotent.
-- Effect lines (line*_effect / line*_value) use our affix effect names, values in hundredths of a percent (1000 = 10%).
-- Auras (aura*_spell / aura*_amount): the aura TYPE comes from that client spell's first effect (gen_vow_spells.py copies
-- it into the Vow's own buff spell, `spell`, with our amount; the server sets the live amount from here). Templates: 33779 Twin Spire Blessing = all damage done %, 37075 Damage Amplification: All = damage taken %, 43833 Increase
-- Health = max health %, 19381 Melee Specialization = physical damage %, 66228 Nether Power = spell (magic) damage %,
-- 44978 Wild Magic = healing done %. icon = SpellIcon.dbc id of the buff (156 Holy Fire for Battle Caster, 3761 siege cannon, 2769 bull rush, 1987 soul leech).
-- ext_heal_pct: heals from someone else change by this many percent (-30 = 30% less).
DROP TABLE IF EXISTS `arpg_vow`;
CREATE TABLE `arpg_vow` (
    `id`            INT UNSIGNED NOT NULL,
    `name`          VARCHAR(48)  NOT NULL,
    `boon`          VARCHAR(160) NOT NULL DEFAULT '',
    `price`         VARCHAR(160) NOT NULL DEFAULT '',
    `sort`          INT UNSIGNED NOT NULL DEFAULT 0,
    `line1_effect`  VARCHAR(32)  NOT NULL DEFAULT '', `line1_value` INT NOT NULL DEFAULT 0,
    `line2_effect`  VARCHAR(32)  NOT NULL DEFAULT '', `line2_value` INT NOT NULL DEFAULT 0,
    `line3_effect`  VARCHAR(32)  NOT NULL DEFAULT '', `line3_value` INT NOT NULL DEFAULT 0,
    `line4_effect`  VARCHAR(32)  NOT NULL DEFAULT '', `line4_value` INT NOT NULL DEFAULT 0,
    `aura1_spell`   INT UNSIGNED NOT NULL DEFAULT 0,  `aura1_amount` INT NOT NULL DEFAULT 0,
    `aura2_spell`   INT UNSIGNED NOT NULL DEFAULT 0,  `aura2_amount` INT NOT NULL DEFAULT 0,
    `aura3_spell`   INT UNSIGNED NOT NULL DEFAULT 0,  `aura3_amount` INT NOT NULL DEFAULT 0,
    `ext_heal_pct`  INT NOT NULL DEFAULT 0,
    `icon`          INT UNSIGNED NOT NULL DEFAULT 0,  -- SpellIcon.dbc id of the Vow buff
    `spell`         INT UNSIGNED NOT NULL DEFAULT 0,  -- the Vow buff (910100 + id): spell_dbc rows from gen_vow_spells.py
    `mechanic`      VARCHAR(32)  NOT NULL DEFAULT '', -- a rule change in code: battle_caster (swing while casting)
    PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO `arpg_vow` (`id`, `name`, `boon`, `price`, `sort`,
    `line1_effect`, `line1_value`, `line2_effect`, `line2_value`, `line3_effect`, `line3_value`, `line4_effect`, `line4_value`,
    `aura1_spell`, `aura1_amount`, `aura2_spell`, `aura2_amount`, `aura3_spell`, `aura3_amount`, `ext_heal_pct`, `icon`, `spell`, `mechanic`) VALUES
(1, 'Battle Caster', 'your weapon keeps swinging while you cast or channel and casts no longer reset the swing; +20% physical damage', '-20% spell damage and healing done', 10,
    '', 0, '', 0, '', 0, '', 0,
    19381, 20, 66228, -20, 44978, -20, 0, 156, 910101, 'battle_caster'),
(2, 'Glass Cannon', '+20% damage done', '+20% damage taken, -15% maximum health', 20,
    '', 0, '', 0, '', 0, '', 0,
    33779, 20, 37075, 20, 43833, -15, 0, 3761, 910102, ''),
(3, 'Juggernaut', '+30% armor, crowd control on you lasts half as long', '-20% damage done, -10% movement speed', 30,
    'armor_pct', 3000, 'cc_reduction_pct', 5000, 'move_speed_pct', -1000, '', 0,
    33779, -20, 0, 0, 0, 0, 0, 2769, 910103, ''),
(7, 'Bloodbound', '10% of all damage you deal heals you', 'heals from others restore 30% less', 70,
    'leech_pct', 1000, 'spell_leech_pct', 1000, '', 0, '', 0,
    0, 0, 0, 0, 0, 0, -30, 1987, 910107, '');
