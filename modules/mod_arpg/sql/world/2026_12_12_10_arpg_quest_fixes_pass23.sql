-- Quest pass 23 (2026-12-12): small fixes from DBErrors.log and the last audits.
-- 32296 Treasures of the Thunder King (Isle of Thunder): Taoshi is the hand-in but had no quest-giver flag (DBErrors.log).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 70320;
-- 31833 Continue Your Training: Master Woo (monk, Peak of Serenity): its PrevQuest 31855 is cut (no giver, Wowhead "no longer
-- available"), so Master Hight never offered it. No prerequisite now (same as 28126 / 24573 in pass 14).
UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE `ID` = 31833 AND `PrevQuestID` = 31855;
