# m32 tasks
- [x] 1. Research: DK skill formulas (chat 2026-12-12), gear survey of plate bots, weapon dps by level (design.md)
- [x] 2. Owner: reference = blue of the level; floor = Warrior logic (safety floor 50% only)
- [x] 3a. `gen_weapon_ref.py` + `2026_12_12_15_arpg_weapon_ref.sql` (levels 1-59: blue ilvl = level + 5; 60-90: item data medians; matches the bot survey)
- [ ] 3b. config Arpg.DkWeapon.Enable / Floor (50) / Cap (200) + loader + `.arpg reload`
- [x] 4. Core factor + unit tests (`Core/WeaponScaling`, `test_weapon_scaling.cpp`: 4 tests)
- [ ] 5. Spell set + hooks (direct, periodic, pets) + `.arpg dk weapon`
- [ ] 6. GM test: test DK, Death Coil on a dummy with reference vs better weapon vs Cruel; Obliterate unchanged
- [ ] 7. Owner check (feel at his DK's level), merge spec, archive
