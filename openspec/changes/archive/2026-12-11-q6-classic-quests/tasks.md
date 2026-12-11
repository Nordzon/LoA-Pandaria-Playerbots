# q6-classic-quests tasks

- [x] 1. Zone list `CLASSIC` (id -> name) in `audit_quests.py`, `--classic` switch; report `docs/CLASSIC-QUEST-AUDIT.md`; numbers in PROGRESS.
- [x] 2. Pass 1 (2026-12-10): Wowhead cut/live check; area / kill / pass / gossip credits for 13892, 13948, 13850, 13900, 14191, 14354, 24577, 24747, 26937, 27097; parked rows in QUEST-BACKLOG "Old world".
- [ ] 3. Further passes (pass 2 2026-12-10: item-spell credits 13565/13910/29037/29040, manacles 25057, 13885 pass credits, 25153 survivors, 13683 Ritual Gems); hard ones to `docs/QUEST-BACKLOG.md` (section "Old world").
- [x] 3b. Pass 3 / 4 (2026-12-10): Outland 19 -> 9, Northrend 27 -> 16, Cataclysm 54 -> 43 (kill / pass / near / spell / gossip credits); audit --outland/--northrend/--cata.
- [x] 3c. Pass 5 (2026-12-10): scouting / "enter X" area credits (Vashj'ir ruins, Dunwald Hovel, Zul'Gurub breadcrumbs); area credit key = (area, quest, credit).
- [x] 3d. Pass 7 (2026-12-11 night): spawns Therazane / Maruut / Seer Olum, Gar'dul ender + tower pass credits, Lab Work GO credits, Finding Beak east, item-spell credits 13988 / 27669 / 26377; broken Cata 38 -> 32, Northrend 16 -> 15, Outland 9 -> 8, old world 17 -> 15.
- [x] 3e. Pass 8 (2026-12-11 night): talk / gossip / area / object / pass credits for 27969, 27511, 29109, 25334, 28267, 27516, 13975, 26219, 26221, 25587, 25514, 28378, 28413, 28409, 28864, 27778; broken Cata 32 -> 18, old world 15 -> 13.
- [x] 3f. Pass 9 (2026-12-11 night): vehicle kills on foot (arpg_quest_kill_credit) 13264/13276/13288/13289, 13003, 28497, 27990, 26154; 12326 wagons pass credit + Mausoleum area; 24695 lever spell credit; 11595 giver/ender; audit skips "REUSE" placeholders. Broken Northrend 15 -> 8, Cata 18 -> 15, old world 11 -> 10.
- [x] 3g. Pass 10 (2026-12-11 night): AUTO_SUBMIT for 6 quests with no hand-in anywhere (28252, 28435, 26553, 29437, 27940, 28745); 27468 / 27622 gossip + staged pass credits; area credits 25951, 26388, 29111 + Nagala talk. Broken Cata 15 -> 10, old world 10 -> 4.
- [x] 3h. Pass 11-12 (2026-12-11 morning, tier 2/3 per the fix-quests skill): APPROX stand-ins for scripted scenes / vehicles (26193 Taylor spawn, 26971 Lorthuna summon on accept, 11022 Supplicant, 10168 D'ore, 10911 warp-gates, 12270 shredders, 25949, 28043, 27715 Martek, 26629 Seahorn head, 28486 ridge, Not a Bug x4, Tirion's Gambit x2, 28598 Fargo, 29726 Little Lu, 29898 Den of Sorrow pool); 14018 giver/ender from Wowhead; real fix 28622 flares; audit sees change-item spells, update-template, quest reward items. Broken Cata 10 -> 2, Northrend 8 -> 0, Outland 5 -> 1, old world 4 -> 0 (left: 13800 probably cut, 25464 / 27922 C++).
- [x] 3i. Pass 13 (2026-12-11 morning): Wowhead check of 148 lower-zone 'not offered' quests; the hand-in NPC also offers the area-pushed kill quests 26105, 26124, 25542, 25543 (APPROX).
- [ ] 4. Full run green, commit + push per pass; OWNER-CHECKS section per pass.
- [ ] 5. Owner check, archive.

**Archived 2026-12-11 (owner decision):** quest fixes are committed right away and tracked in `docs/QUEST-FIXES.md`; spec delta not merged into `openspec/specs`. Open items: quest checks in `docs/OWNER-CHECKS-QUESTS.md` (optional), hard quests in `docs/QUEST-BACKLOG.md`.
