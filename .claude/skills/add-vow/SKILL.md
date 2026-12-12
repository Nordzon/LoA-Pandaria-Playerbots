---
name: add-vow
description: How to add or change a Vow (m17-vows play-style power with a price) in this ARPG server - database row, buff spell for client + server, effect lines, mechanic hooks, test, client patch. Use when asked to create a new Vow, change Vow numbers, or add a Vow skill/mechanic.
---

# Adding a Vow

A Vow (change `openspec/changes/m17-vows`, SPEC 4.12) = **boon + price**, sworn at the companion ("Vows" page), any class,
slot 1 from level 20, slot 2 from 80 (same pool). Owner rules: every Vow costs something; Vow skills cost nothing, cooldown only;
numbers live in SQL / `arpg.conf`, never in code. Catalogue + recorded ideas: `openspec/changes/m17-vows/proposal.md`.

## The pieces (where a Vow lives)
| Piece | File | What |
| --- | --- | --- |
| Definition | `modules/mod_arpg/sql/world/2026_12_03_05_arpg_vows.sql` (`arpg_vow`, DROP + CREATE + INSERT, idempotent) | id, name, boon, price, sort, up to 4 effect lines, up to 3 aura templates + amounts, ext_heal_pct, icon, spell, mechanic, teach_spell |
| Buff spell | `modules/mod_arpg/sql/tools/gen_vow_spells.py` -> `2026_12_03_06_arpg_vow_spells.sql` + `arpg/client-patch/vow_spells.json` | one spell per Vow, id **910100 + vow id**; EXTRA list for helper spells (e.g. 910120 Tumbler's Burst) |
| Code | `modules/mod_arpg/src/Character/Vows.{h,cpp}`, pure rules `Core/Vows.{h,cpp}` (unit tests `arpg/unittests/test_vows.cpp`) | apply / remove, keep-alive, reminder, mechanics, `.arpg vow set|info|list|cast` (`Commands/M9Commands.cpp`) |
| Config | `M9Settings.h` (`Arpg.Vow.*`, prefix in KnownKey) + `conf/arpg.conf.dist` | tuning numbers of mechanics |
| Test | `arpg/tests/77-vows.gmtest` | every Vow: buff amounts, lines, mechanic flags, behaviour |

## Steps
1. **Pick the id** (next free in `arpg_vow`) -> buff spell = 910100 + id, unless taken by an EXTRA spell (910120 Tumbler's
   Burst, 910121 Overflow Shield): then pick a free 9101xx and put it in `arpg_vow.spell` (Overflow 910122, Zealot 910123, DoT Vows 910126+). Spells 910000-919999 are "ours": the core does not
   mark them server-side only (SpellMgr.cpp `// ARPG: m17`), so their auras reach the client.
2. **Row in `arpg_vow`**:
   - *Effect lines* (`lineN_effect`, `lineN_value`): affix effect names from `Core/AffixEffects.cpp` (`leech_pct`,
     `armor_pct`, `cc_reduction_pct`, `move_speed_pct`, `spell_leech_pct`, `thorns_pct`, ...), values in **hundredths of %**
     (1000 = 10%). `EffectTotals::Get` clamps most effects to >= 0 (move speed may go to -50%); add a case there if a new
     negative line is needed (+ unit test).
   - *Auras* (`auraN_spell` = a **template** client spell whose FIRST effect gives the aura type + misc, `auraN_amount` = our
     value). Known templates: 33779 damage done % (all), 37075 damage taken %, 43833 max health %, 19381 physical damage %,
     66228 spell (magic) damage %, 44978 healing done %, 2379 run speed %. Find more: Spell.dbc + SpellEffect.dbc, single-effect
     self auras (`[2]==6` apply aura, `[4]` aura type, `[13]` misc, `[25]==1` caster). Don't reuse 139368 / 106213 (shrines).
   - `ext_heal_pct`: heals from others change (Bloodbound -30). `icon`: SpellIcon.dbc id (search SpellIcon names).
   - `mechanic`: a name the code checks (battle_caster, tumbler, warden, ...). `teach_spell`: a free skill known while sworn;
     taken back when the Vow goes unless the class has it (`ClassSpell`).
   - boon / price text: it IS the buff tooltip ("<Boon>. Price: <price>.") - write real numbers.
3. **Generate the spells**: `py -I modules/mod_arpg/sql/tools/gen_vow_spells.py`, apply both SQL files to the world DB
   (`$TEMP/q.sh world < file` style: mysql with `arpg/scripts/mysql.local.cnf`).
4. **Mechanic code** (only if the Vow changes a rule): add a flag to `Applied`, set it in `Reapply` from `mechanic`, read it with
   `Flag(unit, &Applied::x)`. Existing hooks: `ArpgVowUnitScript::OnAuraApply` (durations: Tumbler roll, Warden CC),
   `OnAuraRemove` (Tumbler's Burst), `OnHeal` (external heals); `ArpgHooks::SwingWhileCasting` (core: Player::Update,
   Unit::AttackerStateUpdate, Spell::HandleAfterCast). A new core hook = tiny `// ARPG:` patch + CODEMAP "Upstream touches".
   Lock-free early exit for hot paths (see `g_battleCasters`).
5. **Test** in `77-vows.gmtest`: `.arpg vow set Arpgtest <slot> <id>`, `.arpg vow info Arpgtest` (live aura amounts
   `auras=<spell>:<a>/<b>`, lines, flags, taught), `.arpg vow cast Arpgtest <spell> [nearest]` (aura durations),
   `.arpg test events Arpgtest` (Rec lines), `.arpg test heal <char> <n> [healer]`, `.arpg test pack Arpgtest 49871 2 aggro`.
6. **Run**: compile check `cmake --build build --config RelWithDebInfo --target modules arpg_unittests -- /m:2 /p:CL_MPCount=6
   /nodeReuse:false`, then `rebuild-and-test.ps1 -Force -Bots off -Filter 77-vows` (owner: slice tests without bots; launch in
   background, it restarts the world). Afterwards bots back on: `write-confs.ps1 -Bots on` + `restart-world.ps1`.
7. **Client patch** (new or renamed buff / icon / tooltip): WoW must be closed, `py -I arpg/client-patch/build-client-patch.py
   --install`. Check a spell reached the client: in game `/run print(GetSpellInfo(910101))`.
8. Docs: proposal table + tasks.md tick, OWNER-CHECKS (new check on top), PROGRESS Now + Log, commit `m17-vows: ...` + push.

## Pitfalls already paid for
- A missile spell (Frostbolt) hits ~1 s after the cast: wait (`~ 2500`) before reading events.
- After strikes the character is in combat: `.arpg vow set ... force` in tests.
- Editing the .gmtest while a run is going makes that run read the new expectations against the old binary.
- Borrowed client spells as buffs show the wrong names: always generate the Vow's own spell.
- spell_dbc spells are SERVERSIDE_ONLY in the core -> invisible auras; our range is exempted (SpellMgr).
- Movement speed totals were clamped to 0 -> Juggernaut's -10% did nothing (EffectTotals::Get).
- A taught skill survives in the saved spellbook: after relog treat a non-class teach_spell as taught.
- `game_tele` positions can be under the terrain (SplintertreePost): use a creature's position (`arpg_test_spot`).
- Monitors: start the tail at the run's own "rebuild-and-test start" line, or old ALL OK / FAIL lines replay.
- A widened weapon mask on the client is not enough for ranged shots: the client still wants a ranged weapon and says "Must have a <first subclass> equipped". Give the client no requirement (item class -1) and clear SPELL_ATTR0_RANGED (0x2) on the client copy (else "Must have the proper item equipped"); the server decides (Gunslinger).
- **Power-cost auras (72) need MiscValueB** = mask of power types; gen_vow_spells.py sets all spent powers for a price, the
  template's mask (mana) for a boon. Before m17b the server rows had 0 = the price did nothing.
- **"Per class" auras** (cast while moving 330, spell mods) only touch spells of the aura spell's family: give each class its own
  helper spell (EXTRA with `class_options` + `all_mask`, like Spellstride 910151-910161) and put it on in Reapply.
- **Client-side checks win first**: no mana -> the client never sends the cast (Blood Magic had to become "half the cost");
  weapon type / ranged flag (Gunslinger) needed the client patch.
- `arpg_vow.requires` ('mana' / 'no_mana') hides a Vow in the window and the companion and refuses it (force skips it).
  The C++ field is `requirement` (`requires` is a C++20 keyword).
- The Vow window (ArpgUI `Vows.lua`) reads `.vow data`; categories = tabs (`arpg_vow.category`).
- **Client DBC rows must be appended sorted by id** (build-client-patch.py `append_dbc_records` sorts now): the client
  binary-searches Spell.dbc, so one row out of order shifts every later Vow's name / tooltip to a neighbour's
  (2026-12-04: Flanker showed Overdrive's text).
- **`spell_dbc` is read by column POSITION** (SELECT *, CustomSpellEntryfmt): column `SpellLevelsId` lands in the interrupts slot and `SpellInterruptsId` in the target-restrictions slot. An interrupts row (e.g. 90) goes in `SpellLevelsId`; in `SpellInterruptsId` it gave Summon Mender "Invalid target" (2026-12-12). Check a spell with `.arpg vow check <char> <spell>` (result 0 = castable).
