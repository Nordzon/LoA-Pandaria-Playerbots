## ADDED Requirements

### Requirement: Old-world leveling quests can be started, done and handed in
Every quest in the old-world leveling zones that the game offers SHALL have a giver and a hand-in in the world and a way to get
each objective, unless it is listed in `docs/QUEST-BACKLOG.md` with what is missing.

#### Scenario: Audit
- WHEN `audit_quests.py --classic` runs after a pass
- THEN the broken count is not higher than before the pass, and each remaining broken quest is in the backlog or the next batch
