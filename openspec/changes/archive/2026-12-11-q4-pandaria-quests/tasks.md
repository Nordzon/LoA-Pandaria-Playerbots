- [x] 1. Audit tool + first report (docs/PANDARIA-QUEST-AUDIT.md): 485 of 1633 Pandaria quests with a problem
- [x] 2. Upstream merge (update-upstream.ps1; build needed a reconfigure, script fixed), tests green, re-run audit (pushed 2026-12-09 03:50)
- [x] 3. TDB 12.1 as a reference (tools/tdb_extract.py -> TSV, no import: the DB user may not create schemas): links for quests with no giver / ender here (186, gen_pandaria_quest_givers.py). TDB has ~no Pandaria spawns.
- [ ] 4. Spawns missing here: from Wowhead map pins (tools/wowhead_spawns.py, z from nearest spawn): 5 givers, Work Orders, Empty Crate, 30 mines, Curious Text. More to come (needs pins; credit bunnies have none)
- [ ] 5. Credit spells without a source: list, script the most common patterns
  - [x] 5a. Generic dummy-spell credit (arpg_quest_spell_credit + spell_arpg_quest_credit, `.arpg test questcredit`): 31004, 30156, 32305, 32637; 29932 by SmartAI gossip
  - [ ] 5b. More patterns (gossip "speak to" credits, Challenger's Ring duels, Sunsong Ranch farm credits)
    - [x] pass 1 (2026-12-09, skill fix-quests): spellclick credit 30927, gossip credit 29733/31077, GO use -> item 29951, kill credit 30695/29753, quest drop 29900; audit counts trap spells + event_scripts summons; hard ones -> docs/QUEST-BACKLOG.md
    - [x] pass 6 (2026-12-10, owner asleep): "speak to" objectives on gossip / quest hello (ArpgHooks::TalkOnHello), kill credit table arpg_quest_kill_credit (31211/31216 on foot), simplified 31084, 31085, 29912, 31130
- [ ] 6. GM test for a sample of fixed quests (starter present, ender present), full run green, commit
- [ ] 7. Wrap-up: audit before/after numbers in PROGRESS + OWNER-CHECKS (quests to try)

**Archived 2026-12-11 (owner decision):** quest fixes are committed right away and tracked in `docs/QUEST-FIXES.md`; spec delta not merged into `openspec/specs`. Open items: quest checks in `docs/OWNER-CHECKS-QUESTS.md` (optional), hard quests in `docs/QUEST-BACKLOG.md`.
