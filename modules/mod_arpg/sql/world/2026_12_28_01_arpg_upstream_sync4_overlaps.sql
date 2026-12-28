-- Upstream sync 2026-12-28 (PRs #320-#372): quests that upstream fixed and our quest passes had already fixed another way.
-- Runs after our older pass files (apply-sql re-applies every file in name order), so the result below is what stays.

-- 30271 Sha Can Awe (Krasarang): upstream 2026_12_26_05 credits all four sha when they die near a Hopeless Monk or Acolyte.
-- Our credit for every kill (pass 18) would count each one twice.
DELETE FROM `arpg_quest_kill_credit` WHERE `quest_id` = 30271;

-- 31130 A Visit with Lorewalker Cho (Jade Forest): upstream 2026_12_26_08 plays the real chores (trim, paint, feed).
-- Our "next to Cho = done" credits (sync 3) would finish them first.
DELETE FROM `arpg_quest_pass_credit` WHERE `quest_id` = 31130;
