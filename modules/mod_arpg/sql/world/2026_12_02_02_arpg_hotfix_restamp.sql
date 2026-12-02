-- mod_arpg (owner 2026-12-02): re-stamp every ARPG hotfix row to "now" on each apply (apply-sql.ps1 runs all files in name
-- order on every rebuild, and the older files re-insert their rows with fixed 2026-11 dates). Keep this file LAST in name order.
-- Why: the 5.4.8 client asks for a hotfix record only when the row's date is newer than its own cache file
-- (Cache\ADB\enUS\Item*.adb, header timestamp). When that cache lost our records (custom items, blank bases, charms -> "?"
-- icons, a shield missing on the model, and no auto-attack with a custom weapon in the main hand), the old dates meant the
-- client never asked again, even after deleting Cache (the new file got a newer stamp). Fresh dates make it re-fetch.
-- Cost: after each rebuild the client re-reads ~16k records in the background for a few minutes after login.
-- Manual fix without a rebuild: run this file, restart the world server (hotfix_data is read only at startup).
SET @arpg_hotfix_date := NOW() - INTERVAL 1 MINUTE;
-- Rows that would collide on the primary key (entry, type, hotfixDate) after the update are removed first.
DELETE h FROM `hotfix_data` h
JOIN (SELECT `entry`, `type` FROM `hotfix_data` WHERE `hotfixDate` >= '2026-11-26' GROUP BY `entry`, `type` HAVING COUNT(*) > 1) d
  USING (`entry`, `type`)
WHERE h.`hotfixDate` >= '2026-11-26'
  AND h.`hotfixDate` < (SELECT m.mx FROM (SELECT `entry` e, `type` t, MAX(`hotfixDate`) mx FROM `hotfix_data` GROUP BY `entry`, `type`) m
                        WHERE m.e = h.`entry` AND m.t = h.`type`);
UPDATE IGNORE `hotfix_data` SET `hotfixDate` = @arpg_hotfix_date WHERE `hotfixDate` >= '2026-11-26';
