-- m15-death-knight-level-one (owner 2026-12-01: "start where undead start and follow that quest line for horde. For
-- alliance it will be Dun Morogh"; Pandaren on the Wandering Isle). Death Knights start at level 1 (write-confs:
-- StartHeroicPlayerLevel 1) at the Warrior's start of: Undead (Deathknell) for Horde races, Dwarf (Coldridge Valley) for
-- Alliance races, Pandaren (Wandering Isle) for Pandaren. Idempotent (re-run after gen_any_race_class's file).
UPDATE `playercreateinfo` d JOIN `playercreateinfo` s ON s.`race` = 5 AND s.`class` = 1
SET d.`map` = s.`map`, d.`zone` = s.`zone`, d.`position_x` = s.`position_x`, d.`position_y` = s.`position_y`,
    d.`position_z` = s.`position_z`, d.`orientation` = s.`orientation`
WHERE d.`class` = 6 AND d.`race` IN (2, 5, 6, 8, 9, 10, 26);

UPDATE `playercreateinfo` d JOIN `playercreateinfo` s ON s.`race` = 3 AND s.`class` = 1
SET d.`map` = s.`map`, d.`zone` = s.`zone`, d.`position_x` = s.`position_x`, d.`position_y` = s.`position_y`,
    d.`position_z` = s.`position_z`, d.`orientation` = s.`orientation`
WHERE d.`class` = 6 AND d.`race` IN (1, 3, 4, 7, 11, 22, 25);

UPDATE `playercreateinfo` d JOIN `playercreateinfo` s ON s.`race` = 24 AND s.`class` = 1
SET d.`map` = s.`map`, d.`zone` = s.`zone`, d.`position_x` = s.`position_x`, d.`position_y` = s.`position_y`,
    d.`position_z` = s.`position_z`, d.`orientation` = s.`orientation`
WHERE d.`class` = 6 AND d.`race` = 24;

-- Deathknell: "Novice Elreth" (28651, handed out by the class trainers) needs one class quest. For a Death Knight the
-- Warrior's two steps count as done (no rewards) once their own prerequisite is turned in, in this order; `then_add` goes
-- straight into the quest log. Coldridge Valley (side-branch class steps) and the Wandering Isle (class-free versions
-- 29404 / 29405) need nothing.
CREATE TABLE IF NOT EXISTS `arpg_dk_quest_skip` (
  `quest_id` INT UNSIGNED     NOT NULL,
  `ord`      TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `then_add` INT UNSIGNED     NOT NULL DEFAULT 0 COMMENT 'quest given right after (0 = none)',
  `note`     VARCHAR(80)      NOT NULL DEFAULT '',
  PRIMARY KEY (`quest_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `arpg_dk_quest_skip`;
INSERT INTO `arpg_dk_quest_skip` (`quest_id`, `ord`, `then_add`, `note`) VALUES
(3095,  1, 0,     'Deathknell: Simple Scroll (Warrior) - after 26801 Scourge on our Perimeter'),
(24969, 2, 28651, 'Deathknell: Charging into Battle (Warrior) -> Novice Elreth');
