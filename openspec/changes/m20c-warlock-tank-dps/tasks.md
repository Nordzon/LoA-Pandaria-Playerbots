# m20c-warlock-tank-dps tasks
- [x] 1 Core `SiphonTargetMult` + unit test
- [x] 2 Settings `Arpg.Warlock.SlashRechargeMs`, `MoltenCoreCastPct`, `MoltenCoreNormalCrit`; SQL `single_target_mult`
- [x] 3 Server: Slash refill + Molten Core cast cut applied on startup / .arpg reload (stock values kept for 0)
- [x] 4 Siphon x2 on one enemy (heal unchanged), DoT ticks fire DoT-tick procs; ArpgUI tooltip line
- [x] 5 Hook `ArpgHooks::SpellCritRoll` (Spell.cpp, CODEMAP) + instant Soul Fire ordinary crit
- [x] 6 Client patch: SpellCategory.dbc row 1358 refill
- [x] 7 `.arpg warlock info|soulfire <char>`; GM 79 section
- [x] 8 Build, restart, GM 79 alone, then full run (65/66; 79's spot crowded by earlier files -> step 60 yd, 79 alone green); client patch rebuilt + installed
- [x] 8b Owner 2026-12-15: Wild Imps' threat counts as the warlock's in Dark Apotheosis (`Arpg.Warlock.ImpThreatToOwner`, core
      redirect per imp hit, no periodic scan - owner: not worth the cost); `.arpg warlock imp|threat`; GM 79
- [x] 8c Owner 2026-12-29: Soul Fire always crits again (`MoltenCoreNormalCrit` default 0, live by config)
- [ ] 9 Owner check: feel on Ranira (Slash every 3 s, Siphon on a single target, instant Soul Fire on Molten Core)
- [ ] 10 Merge deltas, archive
