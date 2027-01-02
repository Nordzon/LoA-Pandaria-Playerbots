-- Quest pass 58 (owner 2027-01-02), Icemist Village, Dragonblight. Event and spots from TrinityCore's TDB. Idempotent.
-- 12064 Chains of the Anub'ar: the quest marker for Tivax the Breaker points at the hut with the braziers, where nobody stood.
DELETE FROM `creature` WHERE `guid` = 9200251;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
  `orientation`, `spawntimesecs`) VALUES
(9200251, 26770, 571, 65, 4163, 1, 1, 4114.66, 2126.05, 159.16, 2.30383, 20);

-- 12069 Return of the High Chief: the key in the Anub'ar Mechanism did nothing. Now it frees Roanauk Icemist, who walks to the
-- square, raises the fallen Icemist Warriors and calls Under-King Anub'et'kan down; his death leaves the husk (spell 47400).
-- The husk that always lay there (spawn 44519) goes: it made the fight pointless.
DELETE FROM `gameobject` WHERE `guid` = 44519 AND `id` = 188462;
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 188463;
UPDATE `gameobject` SET `spawntimesecs` = 120 WHERE `guid` = 49925 AND `id` = 188463;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (26608, 26654, 26656, 26772);
UPDATE `creature_template_addon` SET `auras` = NULL WHERE `entry` = 26654;   -- the prison aura is cast by the script (an evade would bring it back)
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `id` IN (26608, 26654, 26772) AND `map` = 571;
DELETE FROM `waypoints` WHERE `entry` = 2665400;
INSERT INTO `waypoints` (`entry`, `pointid`, `position_x`, `position_y`, `position_z`, `point_comment`) VALUES
(2665400, 1, 4067.68, 2214.18, 151.956, 'Roanauk Icemist - the square');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (47378, 47379);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`,
  `ConditionValue2`, `Comment`) VALUES
(13, 1, 47378, 0, 31, 3, 26772, 'Glory of the Ancestors - Icemist Warrior'),
(13, 3, 47379, 0, 31, 3, 26772, 'Icemist''s Blessing - Icemist Warrior'),
(13, 3, 47379, 1, 31, 3, 26654, 'Icemist''s Blessing - Roanauk Icemist'),
(13, 3, 47379, 2, 31, 4, 0, 'Icemist''s Blessing - players');
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (26608, 26654, 26656, 26772))
  OR (`source_type` = 1 AND `entryorguid` = 188463) OR (`source_type` = 9 AND `entryorguid` IN (2660800, 2665400, 2665401));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(188463,1,0,0,70,0,100,0,2,0,0,0,45,1,1,0,0,0,0,19,26654,0,0,0,0,0,'Anub''ar Mechanism - used with the key - free Roanauk'),
(26654,0,0,1,11,0,100,0,0,0,0,0,18,768,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - spawn - immune, passive, in the prison'),
(26654,0,1,2,61,0,100,0,0,0,0,0,8,0,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - spawn - immune, passive, in the prison'),
(26654,0,2,3,61,0,100,0,0,0,0,0,11,47273,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - spawn - immune, passive, in the prison'),
(26654,0,3,0,61,0,100,0,0,0,0,0,45,1,1,0,0,0,0,9,26656,0,0,0,0,0,'Roanauk - spawn - immune, passive, in the prison'),
(26654,0,4,0,25,0,100,0,0,0,0,0,22,1,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - reset - ready for the key'),
(26654,0,5,0,1,1,100,0,5000,30000,120000,150000,1,0,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - waiting - plea'),
(26654,0,6,0,38,1,100,0,1,1,0,0,80,2665400,2,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - key used - freed'),
(26654,0,7,0,40,0,100,0,1,2665400,0,0,80,2665401,2,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - at the square - call the Under-King'),
(26654,0,8,0,38,0,100,0,2,2,0,0,41,6000,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - Under-King dead - leave'),
(26654,0,9,0,4,0,100,0,0,0,0,0,11,47379,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk - aggro - Icemist''s Blessing'),
(2665400,9,0,0,0,0,100,0,0,0,0,0,22,2,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk freed - walk out'),
(2665400,9,1,0,0,0,100,0,0,0,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk freed - walk out'),
(2665400,9,2,0,0,0,100,0,0,0,0,0,28,47273,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk freed - walk out'),
(2665400,9,3,0,0,0,100,0,0,0,0,0,45,2,2,0,0,0,0,9,26656,0,0,0,0,0,'Roanauk freed - walk out'),
(2665400,9,4,0,0,0,100,0,1500,1500,0,0,53,0,2665400,0,0,0,0,1,0,0,0,0,0,0,'Roanauk freed - walk out'),
(2665401,9,0,0,0,0,100,0,2000,2000,0,0,101,0,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,1,0,0,0,100,0,0,0,0,0,1,2,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,2,0,0,0,100,0,5000,5000,0,0,1,3,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,3,0,0,0,100,0,4000,4000,0,0,1,1,0,0,0,0,0,19,26608,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,4,0,0,0,100,0,4000,4000,0,0,11,47378,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,5,0,0,0,100,0,0,0,0,0,1,4,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,6,0,0,0,100,0,0,0,0,0,45,3,3,0,0,0,0,9,26772,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,7,0,0,0,100,0,7000,7000,0,0,11,47379,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,8,0,0,0,100,0,0,0,0,0,1,5,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,9,0,0,0,100,0,5000,5000,0,0,1,6,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,10,0,0,0,100,0,4000,4000,0,0,1,2,0,0,0,0,0,19,26608,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,11,0,0,0,100,0,5000,5000,0,0,1,7,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,12,0,0,0,100,0,2000,2000,0,0,45,1,1,0,0,0,0,19,26608,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,13,0,0,0,100,0,5000,5000,0,0,19,768,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,14,0,0,0,100,0,0,0,0,0,101,0,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,15,0,0,0,100,0,0,0,0,0,8,2,0,0,0,0,0,1,0,0,0,0,0,0,'Roanauk calls the Under-King down'),
(2665401,9,16,0,0,0,100,0,0,0,0,0,49,0,0,0,0,0,0,19,26608,0,0,0,0,0,'Roanauk calls the Under-King down'),
(26608,0,0,1,11,0,100,0,0,0,0,0,18,768,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - spawn - out of reach on his ledge'),
(26608,0,1,0,61,0,100,0,0,0,0,0,8,0,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - spawn - out of reach on his ledge'),
(26608,0,2,0,1,0,100,0,15000,45000,120000,180000,1,0,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - idle - taunt'),
(26608,0,3,0,38,0,100,0,1,1,0,0,80,2660800,2,0,0,0,0,1,0,0,0,0,0,0,'Under-King - challenged - jump down'),
(26608,0,4,5,6,0,100,0,0,0,0,0,1,3,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(26608,0,5,6,61,0,100,0,0,0,0,0,1,4,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(26608,0,6,7,61,0,100,0,0,0,0,0,11,47400,2,0,0,0,0,1,0,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(26608,0,7,8,61,0,100,0,0,0,0,0,45,1,1,0,0,0,0,9,26772,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(26608,0,8,9,61,0,100,0,0,0,0,0,45,2,2,0,0,0,0,19,26654,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(26608,0,9,0,61,0,100,0,0,0,0,0,41,1500,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King - death - husk, Taunka leave'),
(2660800,9,0,0,0,0,100,0,0,0,0,0,97,15,5,0,0,0,0,8,0,0,4088.68,2219.45,150.305,3.9,'Under-King lands in the square'),
(2660800,9,1,0,0,0,100,0,4000,4000,0,0,101,0,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King lands in the square'),
(2660800,9,2,0,0,0,100,0,0,0,0,0,19,768,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King lands in the square'),
(2660800,9,3,0,0,0,100,0,0,0,0,0,8,2,0,0,0,0,0,1,0,0,0,0,0,0,'Under-King lands in the square'),
(26656,0,0,0,11,0,100,0,0,0,0,0,11,47272,0,0,0,0,0,1,0,0,0,0,0,0,'Prison - spawn - beam'),
(26656,0,1,0,38,0,100,0,1,1,0,0,11,47272,0,0,0,0,0,1,0,0,0,0,0,0,'Prison - beam on'),
(26656,0,2,0,38,0,100,0,2,2,0,0,28,47272,0,0,0,0,0,1,0,0,0,0,0,0,'Prison - beam off'),
(26772,0,0,1,11,0,100,0,0,0,0,0,18,768,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - spawn - lies dead'),
(26772,0,1,2,61,0,100,0,0,0,0,0,8,0,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - spawn - lies dead'),
(26772,0,2,0,61,0,100,0,0,0,0,0,11,29266,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - spawn - lies dead'),
(26772,0,3,4,38,0,100,0,3,3,0,0,28,29266,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - Glory of the Ancestors - rises'),
(26772,0,4,5,61,0,100,0,0,0,0,0,19,768,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - Glory of the Ancestors - rises'),
(26772,0,5,0,61,0,100,0,0,0,0,0,8,2,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - Glory of the Ancestors - rises'),
(26772,0,6,0,38,0,100,0,1,1,0,0,41,6000,0,0,0,0,0,1,0,0,0,0,0,0,'Icemist Warrior - Under-King dead - leave');
-- target 9 (creatures in range): reach 200 yd
UPDATE `smart_scripts` SET `target_param3` = 200 WHERE `target_type` = 9 AND ((`source_type` = 0 AND `entryorguid` IN (26608, 26654))
  OR (`source_type` = 9 AND `entryorguid` IN (2665400, 2665401)));

DELETE FROM `arpg_test_spot` WHERE `name` = 'icemist-prison';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('icemist-prison', 571, 4045.6, 2190.5, 152.3, 1.57, 'quest pass 58: at the Anub''ar Mechanism 188463, 12069');
