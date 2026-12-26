# m59-monster-spells
Owner 2026-12-26 (Ranira, warlock tank, 63, slider +5): ordinary casters hit for 900-1500 through two magic reductions. "We need to scale
this down. A dps would be fried rather quickly, no?"

Measured (client spell data x the core's level formula, against the average health of our casters and bots per level):

| Level | Median bolt +0 | +5 | Hard bolt (top 10%) +5 |
|---|---|---|---|
| 20 | 5% | 8% | 9% |
| 40 | 8% | 11% | 15% |
| 63 | 13% | 19% | 32% |
| 70 | 24% | 34% | 58% |
| 80 | 20% | 28% | 47% |
| 85-90 | 2-4% | 2-5% | 3-7% |

- The formula grows 7.25% per level for nearly every old spell, health between 45 and 84 does not keep up. The slider's +5 is +42% on
  spells; BALANCE 17 planned +10-27% (melee only, spells were not looked at).
- `Arpg.Scale.SpellDamagePct`: % by the victim's level, so a median bolt is about 8% of a damage dealer's health at +0.
- `Arpg.Scale.SpellExtraLevelPct` 50: raised levels count half for spells, +5 = +19%.
- **Top end (owner "go for it", 2026-12-26):** `Arpg.Scale.SpellFormulaPct` lifts only spells on the core's formula from 83 up (x3.3 at 90).
  The formula is a guess by the core's authors (in the code since 2021); the client table for it is empty in 5.4.8. Spells with Blizzard's
  own fixed number show the intent, median / top tenth of a damage dealer's health: 4-8% / 10-20%; at 90 6% / 12%.
- For open-world monsters' direct and periodic spells against players and their pets. Not for instances, weapon strikes, and spells that
  hit for a share of the health (Superunique abilities, Lobs, Arcane Caster). A monster whose OWN level is above yours keeps that step.
- Seen from the owner's side: Fireball 1561 -> 786 before reductions, about 510 for the warlock tank, about 11% of a damage dealer.
