-- mod_arpg quest pass 55: test spots at the Ring of Blood and Altruis. The Mogor (18069) fix that stood here came from upstream
-- the same day (2026_12_27_16_world_mogor_revive.sql); 2026_12_29_00_arpg_upstream_sync5_overlaps.sql hands over to it.
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('nagrand-ring', 530, -716.5, 7925.0, 59.5, 1.5, 'Ring of Blood, Nagrand: next to Mogor (18069) and Gurgthock (18471)'),
('nagrand-altruis', 530, -1545.5, 8784.5, 35.2, 0.5, 'next to Altruis the Sufferer (18417), Nagrand');
