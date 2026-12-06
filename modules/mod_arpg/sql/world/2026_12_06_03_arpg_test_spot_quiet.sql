-- mod_arpg: a quiet test spot (owner 2026-12-06: fight tests flaked with the random bots on - Northshire is a starter zone
-- full of level 1-5 bots killing / pulling the test's monsters; "bots on is the reality"). Open flat ground in Mulgore,
-- south-west of Bloodhoof: no creature within 80 yd, no NPC within 300 yd, no hostile pack within 120 yd, no objects
-- within 60 yd (searched 2026-12-06; height from the navmesh). Mulgore zone level 2-10 = Elwynn's cap, so level
-- expectations stay. Idempotent.
REPLACE INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('mulgore-quiet', 1, -2700, -800, -4.9, 0, 'Quiet open spot SW of Bloodhoof, no bots/creatures/NPCs near (fight tests)');
