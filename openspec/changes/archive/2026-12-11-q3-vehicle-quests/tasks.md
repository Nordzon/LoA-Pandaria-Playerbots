# Tasks: q3-vehicle-quests

- [x] 1 Survey: unreferenced ride / vehicle-summon spells, spawned vehicles without a click, TCPP click diff, quest texts
- [x] 2 26082 To Battlescar!: summon on accept + Grebo gossip, Demolisher action bar, despawn on exit
- [x] 3 26649 Drive-By Piracy: Oarsman gossip, spell position, boat cannon, despawn on exit
- [x] 4 26697 Final Voyage of the Brashtide: Kebok gossip, wind rider flight + handbombs, implicit targets, credit SmartAI, fleet phase
- [x] 5 SQL applied to the world DB (twice: idempotent); playbook section "Summoned vehicles"
- [x] 5b Second sweep (Alliance / 80+): TCPP click port, 24939 shore battery, 26708 siege tank, 4 ride quests via gen_quest_rides.py; applied twice
- [x] 6 World restart + full run ALL OK 20:09 (48 GM files), committed
- [ ] 7 Owner check (OWNER-CHECKS AS 1-5)

**Archived 2026-12-11 (owner decision):** quest fixes are committed right away and tracked in `docs/QUEST-FIXES.md`; spec delta not merged into `openspec/specs`. Open items: quest checks in `docs/OWNER-CHECKS-QUESTS.md` (optional), hard quests in `docs/QUEST-BACKLOG.md`.
