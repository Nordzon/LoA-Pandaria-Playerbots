# m32 design

## Survey (2026-12-12, online bots, equipped items; AP = 2 x Str + 3 x level - 20; dps from ItemDamage DBCs)
Weapon share = weapon part of a normalized hit (dps x 3.3 for 2H, x 2.4 for 1H) / (weapon part + AP / 14 x same speed).

| Levels | Warrior AP / dps / share | Paladin AP / dps / share | DK AP / dps / share |
|---|---|---|---|
| 10-19 | 126 / 12.4 / 0.59 | 87 / 10.1 / 0.62 | 111 / 14.2 / 0.64 |
| 20-29 | 248 / 21.7 / 0.55 | 211 / 18.2 / 0.55 | 197 / 22.3 / 0.61 |
| 30-39 | 404 / 32.7 / 0.53 | 268 / 21.5 / 0.54 | 283 / 30.8 / 0.60 |
| 40-49 | 536 / 34.6 / 0.47 | 445 / 36.2 / 0.54 | 516 / 39.4 / 0.52 |
| 50-59 | 659 / 41.5 / 0.47 | 626 / 41.1 / 0.48 | 682 / 46.6 / 0.49 |
| 70-79 | 1376 / 273 / 0.74 | 1826 / 242 / 0.65 | 1352 / 216 / 0.70 |
| 90 | 14044 / 2861 / 0.74 | 10369 / 2755 / 0.82 | 12275 / 2861 / 0.77 |

Weapon dps inside one level band (item_template, 2H, median ilvl): blue is +20-30% over green; epics +10% to +100%
(levels 50-60 and 90 have the big jumps); Cruel adds 5/10/15/20/25% at levels 1/15/35/60/85.
Casters for comparison: Of the Magus (spell power % 2-10%) can roll on several slots, so a caster stacks about +30%.

## Weapon factor
    W   = average weapon damage of a normalized swing (base dps x 3.3 for 2H / 2.4 for 1H), main hand
    A   = AP / 14 x the same speed
    Wr  = the reference weapon's normalized damage for the DK's level and hand type (arpg_weapon_ref)
    c   = the main hand's total damage % modifier (Cruel and other weapon damage % auras)
    factor = clamp( c x (W + A) / (Wr + A), Floor, Cap )
This is exactly how much a weapon strike changes when the weapon changes, so the weapon-blind skills follow the
weapon strikes and never pass them. At the reference weapon with no Cruel, factor = 1 (today's damage).

Examples (weapon share s from the survey; Unholy assumed ~50% weapon-blind damage):
| Case | Level 30 (s 0.60) | Level 90 (s 0.77) |
|---|---|---|
| blue -> +30% weapon | 1.18 | 1.23 |
| epic (+60% / +73%) | 1.36 | 1.56 |
| Cruel (15% / 25%) | 1.15 | 1.25 |
| epic + Cruel | 1.56 | 1.95 |
| Unholy total, epic + Cruel, today | ~1.28 | ~1.48 |
| Unholy total, epic + Cruel, m32 | ~1.56 | ~1.95 (= a Warrior's strike) |
Cap 200% is never reached by real gear. No gameplay floor (owner: same as a Warrior): a green (~-20% weapon) gives
~0.88 at level 30; the 50% floor only catches odd cases (no weapon).

## Where
- `Core/WeaponScaling.{h,cpp}`: the factor (pure) + unit tests; reference lookup by level.
- `Character/DkWeaponScaling.cpp`: UnitScript `ModifySpellDamageTaken` (direct hits), `ModifyPeriodicDamageAurasTick`
  (diseases, Death and Decay), `ModifyMeleeDamage` + spell hooks for pets whose owner is a DK (Ghoul, Gargoyle, Army).
  Spell set at load: SpellFamilyName DEATHKNIGHT (15) + any damage effect, minus spells with a weapon damage effect,
  minus the exclusion list in `arpg_dk_weapon_scaling` (spell_id, mode include/exclude) for edge cases (70890 Scourge
  Strike shadow part, Dancing Rune Weapon).
- Factor cached per DK, recomputed on equip / stat change (cheap: one division per hit otherwise).
- `.arpg dk weapon <char>`: W, A, Wr, c, factor, spell count. Event `dk weapon factor=...` when Test.RecordEvents.
- Tool `sql/tools/gen_weapon_ref.py` -> `sql/world/YYYY_MM_DD_NN_arpg_weapon_ref.sql`.
