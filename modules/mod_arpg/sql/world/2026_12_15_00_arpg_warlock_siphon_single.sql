-- m20c-warlock-tank-dps (owner 2026-12-15): Demonic Siphon on exactly one enemy deals this x its damage (healing unchanged).
-- Read at startup and by .arpg reload. Idempotent.
REPLACE INTO `arpg_warlock_siphon` (`name`, `value`, `comment`) VALUES
('single_target_mult', 2, 'm20c: damage x this when exactly one enemy is hit (the heal stays what x1 gives)');
