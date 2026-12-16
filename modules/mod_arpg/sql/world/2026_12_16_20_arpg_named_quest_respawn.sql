-- m38-named-quest-respawn (owner 2026-12-16: "exempt NAMED quest mobs, make it 30 seconds. Example: I have to kill Grol now.
-- Don't include ordinary mobs that are part of a quest please like boards and such."). Idempotent; rebuilt from the world data.
-- Named quest mob = an open-world creature with 1-3 spawns outside instances and no NPC function (npcflag 0) that is
-- a quest kill target, gives kill credit for one, or drops a quest-only item (same three rules as 2026_12_08_00's quest
-- respawn). Objects are never in it. Its spawns respawn after Arpg.Respawn.NamedQuestSeconds (30) instead of the open-world
-- minimum Arpg.Respawn.MinSeconds (180). Read at startup / .arpg reload (Scaling/WorldScaling).
CREATE TABLE IF NOT EXISTS `arpg_named_quest_mob` (
  `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
  `spawns` INT UNSIGNED NOT NULL DEFAULT 0,
  `name` VARCHAR(100) NOT NULL DEFAULT ''
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod_arpg m38: named quest mobs (fast respawn)';
DELETE FROM `arpg_named_quest_mob`;
INSERT INTO `arpg_named_quest_mob` (`entry`, `spawns`, `name`)
SELECT t.`entry`, COUNT(c.`guid`), t.`name`
FROM `creature_template` t
JOIN `creature` c ON c.`id` = t.`entry` AND c.`map` NOT IN (SELECT `map` FROM `instance_template`)
WHERE t.`npcflag` = 0 AND t.`npcflag2` = 0
  AND (t.`entry` IN (SELECT `objectId` FROM `quest_objective` WHERE `type` = 0 AND `objectId` > 0)
    OR t.`KillCredit1` IN (SELECT `objectId` FROM `quest_objective` WHERE `type` = 0 AND `objectId` > 0)
    OR t.`KillCredit2` IN (SELECT `objectId` FROM `quest_objective` WHERE `type` = 0 AND `objectId` > 0)
    OR t.`entry` IN (SELECT DISTINCT t2.`entry` FROM `creature_template` t2
                     JOIN `creature_loot_template` l ON l.`entry` = t2.`lootid`
                     WHERE t2.`lootid` > 0 AND l.`ChanceOrQuestChance` < 0))
GROUP BY t.`entry`, t.`name`
HAVING COUNT(c.`guid`) BETWEEN 1 AND 3;

-- GM test 10-world-scaling: a spot 25 yd from Hogger (spawn 177848, does not move).
DELETE FROM `arpg_test_spot` WHERE `name` = 'elwynn-hogger';
INSERT INTO `arpg_test_spot` (`name`, `map`, `x`, `y`, `z`, `o`, `comment`) VALUES
('elwynn-hogger', 0, -10113, 672, 37, 3.14, 'm38: 25 yd east of Hogger (named quest mob, respawn 30 s)');
