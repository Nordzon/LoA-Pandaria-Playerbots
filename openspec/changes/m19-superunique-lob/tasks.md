# Tasks: m19-superunique-lob

- [x] 1 Proposal + owner decisions (2026-12-04: 2.5 s flight (first 2 s), own 5-10 s timer, six colours, 10%/s DoT only, leave = gone,
      one colour per Superunique, two pools fine, pets half)
- [x] 2 Core: LobColourFor (theme from name / creature type), LobDue, InsideCircle + unit tests
- [x] 3 Preview: `.arpg lob preview <char> <missileSpell> <artSpell> [artRadius]` (any existing spell, helper 15 yd away)
- [x] 4 Owner picked the pool looks in game (2026-12-05): Toxic Slime, Charred Earth, Frost Trap, Consuming Darkness, Holy Word: Sanctuary, Lightning Cloud -> Arpg.Lob.Art
- [ ] 5 Spells: gen_lob_spells.py (6 missiles 910200-910205 fixed flight, 6 debuffs 910210-910215), SQL + lob_spells.json,
      build-client-patch.py reads every *_spells.json; install patch (WoW closed)
- [x] 6 Lob runtime: timer per Superunique, throw, pools (AreaTrigger art), enter / leave scan, DoT + effect, pets half,
      cleanup on death / evade; `.arpg lob throw <char> [colour]`, `.arpg lob info <char>`
- [x] 7 Tests (78-lob ALL OK 23:56; pet / two pools / other colours left to the owner check BD): unit (colours, due), 78-lob.gmtest (flight 2 s near and far, inside -> debuff + ticks, leave -> gone,
      silence / disarm / slow / miss chance present, pet half, two pools)
- [x] 7b Alert in ArpgUI Mechanics.lua (owner 2026-12-04): ARPGM|lob|throw/enter/leave, countdown + "leave the pool"; `/arpgmech lob [colour]`
- [x] 7c Owner 2026-12-05 "can't see the missile in fights" (melee range: 2.5 s over 3 yd barely moves): X marker where it lands
      until the pool appears (Arpg.Lob.MarkerArt, owner picks the art in game) + missile launched Arpg.Lob.LaunchHeight yd above
      the Superunique (invisible thrower); 78-lob checks launch=above marker=
- [x] 7d Owner 2026-12-05 "missile appears some time after the Lob starts": thrower summoned Arpg.Lob.LaunchPrepareMs early
- [ ] 8 Docs: SPEC, CODEMAP, OWNER-CHECKS BD, PROGRESS; rebuild + full run; commit
- [ ] 9 Merge deltas into openspec/specs, archive
