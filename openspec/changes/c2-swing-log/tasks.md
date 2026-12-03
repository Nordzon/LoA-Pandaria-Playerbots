# Tasks: c2-swing-log

- [x] 1 SwingLog.{h,cpp}, Arpg.Test.SwingLog (conf, KnownKeys), installed in mod_arpg.cpp
- [x] 2 Rebuild + full run; owner test: client sends NO CMSG_ATTACKSWING while broken (debug capture 21:58), Death Grip
      unlocks it per mob (22:09 capture: CMSG_ATTACKSWING right after the grip); aggro / taunt do not
- [x] 3 Logger registered only when Arpg.Test.SwingLog = 1 at startup (default 0; live conf 1), cheap per-packet check
- [x] 4 Side find: "?" custom items = client hotfix cache + old hotfix dates (2026_12_02_02_arpg_hotfix_restamp.sql, runs
      last on every apply); restart-world.ps1 starts authserver only after the world is up + 60 s
- [x] 5 Workaround Character/AbilityAttack (Arpg.Combat.AbilityStartsAttack = 1): a melee ability starts the swing
      server-side for real players
- [x] 6 Flight recorder: last 200k packets per real client in memory, dump on the first server-started swing (1 per
      10 min) or `.arpg test flightdump <char>` -> <LogsDir>/flight/. Full run ALL OK 23:01
- [x] 6b Trigger waits 600 ms (the client sends CMSG_ATTACKSWING just after the cast), own strikes in melee range only;
      logs every SMSG_ATTACK_SWING_ERROR (code, distance, facing, phases) and SMSG_SET_PHASE_SHIFT; `.arpg test swingreset
      <char> dead|cancel|stop|bad`. Phase-169 theory tested and dropped. Full run ALL OK 01:05
- [ ] 7 Owner plays; next break -> read the flight dump around the trigger (quest pickup / turn-in / level-up:
      SMSG_SET_PROFICIENCY?) -> root-cause fix, then archive
- [x] 8 Owner 2026-12-03: damaging spells start the swing too (Arpg.Combat.SpellStartsAttack, any range; never damage-breakable CC or a target held by one; no log/dump for spells) - code written
- [x] 9 Rebuild + full run ALL OK 13:13 (48 GM files), committed
- [ ] 10 Owner check (OWNER-CHECKS AQ)
