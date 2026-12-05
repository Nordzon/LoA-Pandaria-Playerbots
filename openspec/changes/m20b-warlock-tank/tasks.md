# Tasks: m20b-warlock-tank

- [x] 1 Proposal + owner decisions (2026-12-05: phases OK, Vengeance 50%, stamina +25%, guard 25% for 40 Fury / 6 s,
      Slash heal 15%, Unending Resolve 2 min in DA, AoE taunt on an existing warlock AoE)
## Phase 1 (server only)
- [x] 2 Settings Arpg.Warlock.* (VengeanceSpPct, TankStaminaPct, TankArmorPct, FuryPerPctTaken, SlashHealPct,
      TankResolveCooldownSec) in M9Settings + arpg.conf.dist + KnownKey (prefix Arpg.Warlock. already there)
- [x] 3 Core: pure maths (Vengeance spell power from the stock amount, fury from damage taken, slash heal) + unit tests
- [x] 4 Spell-power Vengeance: custom buff spell (spell power aura, 20 s), fed from damage taken in DA, removed on DA end
- [ ] 5 Stamina + armor in DA (Demonic Hide 910170 eff1 stamina / eff2 item armor, amounts from config) [x code]; measure cloth vs Guardian armor -> TankArmorPct
- [x] 6 Fury from damage taken in DA; Demonic Slash self-heal; Unending Resolve cooldown in DA
- [x] 7 Voidwalker Suffering auto-cast off in DA (back on when DA ends)
- [x] 8 Tests: unit test_warlock_tank (Vengeance, fury, heal); 79-warlock-tank (stamina/armor amounts, hit -> fury + Vengeance,
      gone on DA end); Slash heal, Resolve cooldown, pet taunt = owner check (needs a real warlock)
- [ ] 9 (owner 2026-12-05: phases 1 + 2 in one client patch) Docs (SPEC, CODEMAP, OWNER-CHECKS), rebuild + full run, commit; owner plays a dungeon as tank
## Phase 2 (client patch)
- [x] 10 Demonic Bulwark 910172 (40 Fury, 6 s, -25% physical; spell_arpg_warlock_bulwark checks stance + Fury), learned with DA (spellbook)
- [x] 11 Hellfire cast in DA: Provocation on every enemy within Arpg.Warlock.TankAoeTauntRange, once per TankAoeTauntCdMs
- [x] 12 Dungeon Finder tank role: owner 2026-12-05 "allow ALL warlocks" -> client ChrSpecialization Demonology role = tank
      (build-client-patch.py, Arpg.Warlock.TankRole); server accepts any role
- [ ] 13 Merge deltas, archive
- [ ] 14 Demonic Siphon (owner 2026-12-05): Fury AoE lifesteal spender, dark circle + green rays - proposal sent, waiting for go
