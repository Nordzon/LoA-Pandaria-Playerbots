# m32-dk-weapon-scaling

## Why
Owner 2026-12-12: players say Unholy and Frost Death Knights "have low gear scaling"; "can you foresee some weapon damage
scaling into all skills, make sure it doesn't get overtuned - check gear around this level and other classes".

On this server (research 2026-12-12, chat tables + `design.md`):
- Obliterate, Frost Strike, Scourge Strike, Festering Strike, Plague Strike, Heart Strike, Blood Strike and white swings
  use weapon damage: a better weapon and the Cruel affix (weapon damage % 5-25%) raise them.
- Death Coil, Icy Touch, Howling Blast, both diseases, Death and Decay, Blood Boil, the Soul Reaper burst, Pestilence,
  Unholy Blight, Remorseless Winter / Necrotic / Death Siphon and the pets (Ghoul, Gargoyle, Army of the Dead) only use
  attack power, with small coefficients and big flat parts. A weapon upgrade or Cruel does nothing for them.
- Roughly half of Unholy's damage (and Frost's AoE / dual-wield damage) is in that second group, so a weapon upgrade gives
  a DK about half of what it gives a Warrior.
- Gear is not the problem: online bots of the three plate classes carry the same weapons and attack power at every level
  (survey in `design.md`).

## Scope
- Every damaging Death Knight spell that does not already use weapon damage, and the DK's pets, get a **weapon factor**:
  the DK's normalized weapon hit divided by the normalized hit of a **reference weapon** for the DK's level.
  - Reference gear = today's damage, unchanged (no buff at the reference, so no new baseline to balance).
  - Better weapon / Cruel = the same % gain a weapon strike (Obliterate, Mortal Strike) gets from it, no more.
  - Floor `Arpg.DeathKnight.WeaponFloorPct` and cap `Arpg.DeathKnight.WeaponCapPct` (pct) as a safety net; `Arpg.DeathKnight.WeaponScaling`.
- Reference weapon per level: table `arpg_weapon_ref` (level, 2H dps, 1H dps), generated from item_template + ItemDamage
  DBCs by a tool script; editable, `.arpg reload` picks it up.
- Not in scope: heals and absorbs (Death Strike, Death Coil on allies, Anti-Magic Shell), spells that already use weapon
  damage (no double scaling), Scourge Strike's shadow part (it is a share of the physical hit, already scaled), Dancing
  Rune Weapon (copies the DK's strikes), other classes (the rule is generic and could be offered to them later).

## Owner decisions (2026-12-12)
1. Reference weapon = the blue (rare) weapon of the level.
2. Floor: "Same logic as warrior, basically weapon dictates a larger portion of damage than AP" - no 90% floor: a weaker
   weapon lowers the weapon-blind skills exactly as it lowers a Warrior's strikes. `Arpg.DeathKnight.WeaponFloorPct` stays only as a
   safety net (default 50%, e.g. no weapon at all); `Arpg.DeathKnight.WeaponCapPct` 200%.
