-- m32-dk-weapon-scaling (owner 2026-12-12): which Death Knight damage follows the weapon factor.
-- Default rule (code): every Death Knight family spell with a damage effect and no weapon damage effect.
-- kind 'spell' + mode 'exclude': never scaled (already a share of a weapon hit); 'spell' + 'include': scaled though the
-- rule misses it. kind 'creature' + 'include': the DK's pet / guardian with this entry is scaled (melee and spells).
CREATE TABLE IF NOT EXISTS `arpg_dk_weapon_scaling` (
  `kind` VARCHAR(8) NOT NULL,
  `id` INT UNSIGNED NOT NULL,
  `mode` VARCHAR(8) NOT NULL DEFAULT 'include',
  `comment` VARCHAR(120) NOT NULL DEFAULT '',
  PRIMARY KEY (`kind`, `id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg m32: DK weapon factor spells / pets';
DELETE FROM `arpg_dk_weapon_scaling`;
INSERT INTO `arpg_dk_weapon_scaling` (`kind`, `id`, `mode`, `comment`) VALUES
('spell', 70890, 'exclude', 'Scourge Strike shadow part: a % of the physical hit, already weapon-scaled'),
('creature', 26125, 'include', 'Risen Ghoul (Raise Dead)'),
('creature', 27829, 'include', 'Ebon Gargoyle (Summon Gargoyle)'),
('creature', 24207, 'include', 'Army of the Dead Ghoul');
