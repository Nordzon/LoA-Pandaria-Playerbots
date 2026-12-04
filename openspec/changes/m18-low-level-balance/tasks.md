# Tasks: m18-low-level-balance

- [x] 1 Proposal + owner decisions (2026-12-04: overland +2..-1 +10%, small skills 50% max HP interruptible, cycle 3-5 s,
      CC 70/90/99 in a row incl. silences / lockouts, quest affixes normal below 60, chain green below 20)
- [x] 2 Core: PickFour, MechanicHitMax, MechanicStep, CcReductionPct / CcReducedMs / ParsePctList + unit tests
- [x] 3 Mechanics: four shapes, the cycle, small skills (`.arpg superunique mechanic <char> <shape> s`), CC resistance
      (UnitScript + ArpgHooks::InterruptLockout), `.arpg superunique cc`
- [x] 4 Items: QuestRollScope (quest / chain blanks), chain green below 20, drop tables; overland config
- [x] 5 Tests: 73-mechanics (small hit / interrupt, CC steps + reset), 74-quest-chains (green below 20)
- [x] 6 Rebuild + full run ALL OK 12:48 (50 GM files, bots on); commit; OWNER-CHECKS BC
- [ ] 7 Merge deltas into openspec/specs, archive
