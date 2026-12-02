# q1-quest-travel-fixes

**Why:** owner 2026-12-02 (Morda): "We're Here to Do One Thing, Maybe Two..." (25945) could not be handed in, Saurboz's
"?" stayed grey. The quest is an event quest (SpecialFlags 2): it only completes from the Krom'gar Wagon ride to the Fold,
so a player who travels there any other way is stuck.

**Scope:** `sql/world/2026_12_02_00_arpg_quest_travel_fixes.sql` clears the event flag of 25945 (plain report quest).
Further "ride-only" quests that strand players go into the same file.
