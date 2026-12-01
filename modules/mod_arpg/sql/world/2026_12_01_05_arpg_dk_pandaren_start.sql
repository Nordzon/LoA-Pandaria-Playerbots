-- m15b-dk-pandaren-start (owner 2026-12-01: "add that for Panda DK's"): a Pandaren Death Knight starts the Wandering Isle
-- like the Pandaren Warrior whose outfit it wears: "Much to Learn" (30045) from the create-cast "Starting quest" (107922),
-- the Trainee's Sword taken away (108059) and won back in "The Lesson of the Iron Bough" (30038). Idempotent.
-- (mod_arpg re-casts the create spells after its first-login outfit swap, which hands the sword back.)
DELETE FROM `playercreateinfo_cast_spell` WHERE `raceMask` = 8388608 AND `classMask` = 32;
INSERT INTO `playercreateinfo_cast_spell` (`raceMask`, `classMask`, `spell`, `note`) VALUES
(8388608, 32, 107922, 'Pandaren - Death Knight - Starting quest (ARPG m15b, the Warrior''s)'),
(8388608, 32, 108059, 'Pandaren - Death Knight - Remove weapon (ARPG m15b, the Warrior''s)');
-- The Warrior's two class steps also for Death Knights (1 -> 1|32).
UPDATE `quest_template_addon` SET `AllowableClasses` = `AllowableClasses` | 32 WHERE `ID` IN (30045, 30038) AND `AllowableClasses` & 1;
