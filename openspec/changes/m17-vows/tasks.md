# Tasks: m17-vows

- [x] 1 Proposal + owner decisions (one slot + second later, free switch with 5 min cooldown, any class any Vow, first seven)
- [ ] 2 Design: hook points (swing while casting, no swing reset, weapon splash, ranged chain, ranged-ability weapon check,
      healing-received aura), client patch for Gunslinger (SpellEquippedItems.dbc), table layout
- [x] 3 SQL: arpg_vow (slice 1: Glass Cannon, Juggernaut, Bloodbound), characters: character_arpg_vow
- [x] 4 Core/Vows (slots, cooldown, aura sums, external heal) + 4 unit tests (pass)
- [x] 5 Vow manager (Character/Vows): load, set / clear / cooldown / restore at login, effect lines + auras, buff display, `.arpg vow ...`
- [x] 6 Companion "Vows" page
- [x] 6b Owner: companion reminder (chat bubble, every Arpg.Vow.ReminderSeconds = 60, out of combat) while a slot is empty
- [x] 6c Owner: real Vow buffs - one spell per Vow (910100 + id: name, tooltip with boon / price, icon, permanent, can't cancel,
      survives death): `sql/tools/gen_vow_spells.py` -> server spell_dbc rows + `arpg/client-patch/vow_spells.json` -> client patch
- [x] 7a Battle Caster: core hook ArpgHooks::SwingWhileCasting (Player::Update, AttackerStateUpdate, HandleAfterCast), buff
      910101 (physical +20, spell damage -20, healing done -20); SpellMgr: spells 910000-919999 reach the client
- [x] 7b Tumbler (Roll taught, 50% duration for non-Monks, Tumbler's Burst 910120 +40% speed 3 s), Warden (Hammer of Justice
      taught as Shackle 3 s, crowd control cast +50%); arpg_vow.teach_spell (owner: Vow skills free, cooldown only)
- [x] 7c Reaver (weapon-hit splash), Volley (ranged chain), Arcing (single-target spell chain), Executioner (low-health bonus);
      helpers HostilesNear / DealOurDamage / InOurDamage shared from Loot/AffixEffects
- [x] 7d Skill `.claude/skills/add-vow/SKILL.md` (owner: "create a skill for yourself ... so we don't re-invent hot water")
- [x] 7e Pyre (core hook ArpgHooks::HitDealt), Momentum, Unstoppable, Packleader, Echo, Phalanx
- [x] 7f Healer Vows (Martyr's Oath, Sanctuary, Overflow, Zealot, Guardian Angel, Field Medic; Field Medic chains ArpgHooks::CastTime); DoT Vows (Withering, Lingering, Contagion, Fester, Plaguebearer); bots with Vows (role pools, Arpg.Vow.Bot*); docs/VOWS.md
- [x] 7g Gunslinger: client patch widens Hunter ranged-only spells; core hook ArpgHooks::WeaponFitsSpell (Item::IsFitToSpellRequirements); ranged damage mirrors the main-hand melee weapon
- [x] 7h Gunslinger range (owner 2026-12-04, option 2): core hook ArpgHooks::SpellMaxRange (Spell::CheckRange) caps shots with a melee weapon at Arpg.Vow.GunslingerRange (8); client patch: no weapon requirement + no ATTR0_RANGED on Hunter shots
- [ ] 7 Mechanics: Battle Caster, Reaver, Volley, Gunslinger, Bloodbound (30%), Tumbler (Dodge Roll), Warden (Shackle + longer CC); Glass Cannon / Juggernaut are lines only
  - [x] 7i Zealot heals other group members only (ally_atonement_pct, owner 2026-12-04)
- [ ] 8 Client patch: Gunslinger weapon rule; owner reinstalls
- [x] 9 GM test 77-vows (slice 1; rebuild-and-test -Bots off -Filter 77-vows)
- [ ] 10 Rebuild + full run, commit; OWNER-CHECKS
