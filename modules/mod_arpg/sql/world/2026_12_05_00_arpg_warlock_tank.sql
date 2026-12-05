-- m20b-warlock-tank (owner 2026-12-05): Demonic Bulwark 910172 checks Dark Apotheosis and spends Demonic Fury. Idempotent.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_arpg_warlock_bulwark';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (910172, 'spell_arpg_warlock_bulwark');
