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
- [x] 14 Demonic Siphon 910173 (owner 2026-12-05 go): Drain Life button in DA (aura 332 on Demonic Hide, Drain Life mask), 30 Fury,
      8 yd, 8 x level + 60% SP per enemy, heals 30%, 1.5 s cooldown, Consuming Darkness circle 1 s, ray from each enemy
      (candidates 910180-910185); `.arpg warlock siphon <char>`; test 79
- [x] 15 (2026-12-05: Soul Siphon 910182) Owner picks the ray look (Arpg.Warlock.SiphonRay), then drop the other candidates
- [x] 16 Owner 2026-12-06: Siphon like any spell (damage-done bonuses + crit roll), Harvest Life +25% Siphon damage and healing;
      numbers in arpg_warlock_siphon (DB, .arpg reload; wins over arpg.conf); Harvest Life tooltip via client patch spell_text
- [x] 17 Owner 2026-12-07: Siphon 60 Fury, 20% upfront + 18 s DoT (3 s ticks, snapshot per stack, 5 stacks, a new one replaces
      the oldest, ticks lifesteal); debuff 910174; arpg_warlock_siphon upfront_pct / dot_ms / dot_tick_ms / dot_max_stacks;
      Core SplitSiphon / AddSiphonStack + unit tests
- [x] 18 Owner 2026-12-10: Siphon plays a cast animation on the warlock (the borrowed Drain Life look is a channel, so the
      instant cast showed none): `Arpg.Warlock.SiphonEmote` (463 SpellCastOmni, live-changeable), GM 79 checks `emote=463`
- [x] 19 Build + restart, GM 79 alone (00:13 pass); owner picked 463
