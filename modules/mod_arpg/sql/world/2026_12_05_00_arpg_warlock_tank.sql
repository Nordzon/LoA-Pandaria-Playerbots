-- m20b-warlock-tank (owner 2026-12-05): Demonic Bulwark 910172 checks Dark Apotheosis and spends Demonic Fury. Idempotent.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_warlock_bulwark';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (910172, 'spell_arpg_warlock_bulwark');
-- Demonic Siphon 910173 (Drain Life in Dark Apotheosis): stance + Fury check, AoE drain and heal.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_warlock_siphon';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (910173, 'spell_arpg_warlock_siphon');
