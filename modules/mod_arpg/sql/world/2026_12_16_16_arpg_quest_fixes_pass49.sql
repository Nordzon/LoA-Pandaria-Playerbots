-- Quest pass 49 (2026-12-16, owner report): open-world monsters whose stock SmartAI casts a quest teleport on the player
-- they fight. Found by: smart_scripts combat casts (target victim) of spells with a spell_target_position row.
-- * Illycor 41163 (Blasted Lands): 'The Reckoning: Cancel Phase and Teleport' 84257 every 14-22 s -> Western Plaguelands
--   (1536, -1685; the Forsaken quest 27144's event spell). The owner was sent there mid-fight.
-- * Acidic / Bubbling Swamp Ooze 4393 / 4394 (Dustwallow): 'Old Friends: Quest Accept & Bind' 73135 -> Lost Isles (map 648)
--   and sets the hearthstone there.
-- Wrong spell ids in TDB; the rest of their scripts stays. Dungeon teleports (Zevrim, Immol'thar) and the Isle of Thunder
-- scenario casts (Jaina 68609, Rathaella 68049) are intended and kept.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `action_type` = 11 AND
  ((`entryorguid` = 41163 AND `action_param1` = 84257) OR (`entryorguid` IN (4393, 4394) AND `action_param1` = 73135));
