# m32 tasks
- [x] 1. Research: DK skill formulas (chat 2026-12-12), gear survey of plate bots, weapon dps by level (design.md)
- [x] 2. Owner: reference = blue of the level; floor = Warrior logic (safety floor 50% only)
- [x] 3a. `gen_weapon_ref.py` + `2026_12_12_15_arpg_weapon_ref.sql` (levels 1-59: blue ilvl = level + 5; 60-90: item data medians; matches the bot survey)
- [x] 3b. config `Arpg.DeathKnight.WeaponScaling` / `WeaponFloorPct` (50) / `WeaponCapPct` (200) + loader in LoadDeathKnight (`.arpg reload`)
- [x] 4. Core factor + unit tests (`Core/WeaponScaling`, `test_weapon_scaling.cpp`: 4 tests)
- [x] 5. Spell set (DK family damage, no weapon effect, `arpg_dk_weapon_scaling` include/exclude + pets 26125/27829/24207) + UnitScript hooks (direct, periodic, pet melee) in `Character/DeathKnight.cpp` + `.arpg dk weapon <char> [spell]`
- [x] 6. GM tests: `93-dk-weapon` (spell list, reference = 1.000, Cruel, green < 1) + `dk/75a` live Death Coil hit (test-dk.ps1): green in run 6 (2026-12-12 17:30)
- [ ] 7. Owner check (feel at his DK's level), merge spec, archive
