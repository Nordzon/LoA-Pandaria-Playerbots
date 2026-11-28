# m10-caster-power: earned power for casters and healers (affixes)

## Why (owner 2026-11-28)
"I want to touch the spell pushback specifically. Earned loot so we reward playing these classes later with power. Like
healing yourself grants shields or emits different damage types with high % chance (from items, starting at low procs)."
"We also want lifeleech from physical and spell life leech on items." "Steady also needs to protect you on a pack-basis.
... add an AoE variant ... with good %'s, but lower damage."

## Scope (all values T1 -> T5, tiers unlock at 1/15/35/60/85)
- Vampiric (prefix, weapons/rings): life leech now from PHYSICAL damage only (0.5 % -> 3 %).
- of the Soul-Drinker (suffix): life leech from SPELL damage incl. DoT ticks (0.5 % -> 3 %).
- Steady (prefix, armour/off-hand): spell pushback -10 % -> -70 % (Suppression aura 87330 with our amount) AND per attacker
  beyond the first (up to 4) value/10 less damage taken (T5: -7 % each, -28 % max).
- of Warding Light (suffix): healing yourself shields you for 5 % -> 25 % of the heal (the Warding absorb pool).
- Searing / Frozen / Crackling / Hallowed (prefixes): chance on any heal you cast (5 % -> 35 %) to hit your target for
  20 % -> 60 % of the heal (fire / frost / nature / holy).
- of the Inferno / Blizzard / Tempest / Dawn (suffixes): chance 10 % -> 45 % to hit every enemy within 8 yd (up to 10) for
  10 % -> 30 % of the heal.
- New lines roll only on items carrying Intellect (`arpg_affix.item_stat` = 5, new column).
- Client patch: tooltip texts for the 11 new effects (rebuilt, installed).
