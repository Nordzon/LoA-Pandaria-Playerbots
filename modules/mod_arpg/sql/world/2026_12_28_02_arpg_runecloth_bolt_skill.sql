-- Bolt of Runecloth (18401) is taught at Tailoring 245 instead of 250 (owner 2026-12-28: could not get past 245 with the
-- recipes at hand). Every tailoring trainer, and the companion's trainer list, which is built from these rows.
UPDATE `npc_trainer` SET `reqskillvalue` = 245 WHERE `spell` = 18401 AND `reqskill` = 197;
