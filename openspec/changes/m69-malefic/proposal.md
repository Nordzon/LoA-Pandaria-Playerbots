# m69-malefic
Why (owner 2026-12-28): "I've been thinking about the Cruel affixes we have for weapons. Is there any similar affixes for casters?
... I want Malefic to roll on main and off-hand items. Much like Cruel should roll of off-hands as well and ideally not duplicate
with a shield in hand." No limit by the item's stats (any class wears anything); more weight for Intellect builds instead.

Scope
- New prefix **Malefic**: +3% (T1) .. +15% (T5) spell damage and healing, main and off hand (weapons, shields, books and orbs).
  Lines add up. Magic spells, their damage over time, class heals, demons / pets. Weapon strikes stay with Cruel.
- Three times the roll weight for Intellect specs (`Arpg.Loot.MaleficCasterWeightPct`).
- Cruel rolls on every off-hand item too (off-hand weapons could not, shields and books neither).
- Enhancement with a shield (m50): the main weapon's Cruel no longer counts twice (owner: "Players will just have to itemize with
  Cruel"); `Arpg.Shaman.ShieldCruelPct` is gone. Cruel on the shield counts like any other Cruel line.
Not in scope: Cruel's weight per build, Exotic gem / enchant of Malefic.
