## ADDED Requirements

### Requirement: Pandaria quests can be started and handed in
Every real Pandaria quest (not a placeholder, tracking or unavailable quest) SHALL have a quest giver and a hand-in that exist in
the world (spawned creature or object, an item, a spell or a script), as reported by `audit_quests.py`.

#### Scenario: Quest that had no quest giver
- WHEN the audit lists a quest with "no starter in the world" and TrinityCore's data names its quest giver
- THEN after the fix the quest giver offers the quest in game and the audit no longer lists it
