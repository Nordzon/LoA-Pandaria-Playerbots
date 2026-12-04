# m20-warlock-tank: Dark Apotheosis tanking (owner 2026-12-04: "crit passive is enough")

## Findings (5.4.8 spell data)
- **Taunt**: Provocation (97827, Dark Apotheosis) has the same effects (taunt + attack-me, +200% threat), physical school,
  "always hits" attribute (SPELL_ATTR3_IGNORE_HIT_RESULT) and range as Taunt 355 / Dark Command 56222 / Hand of Reckoning
  62124. Only difference: it can trigger procs. Bosses treat it like any other taunt - nothing to change.
- **Crit**: every real tank spec gets a PASSIVE "6% less chance to be critically hit" (no cooldown): Bear Thick Hide 16931
  (all attacks), Prot Warrior Unwavering Sentinel 29144 (melee), Prot Paladin Guarded by the Light 53592 (melee),
  Brewmaster Stance of the Sturdy Ox 115069 (all), Blood Presence 48263 (melee). Dark Apotheosis (114168) has none:
  -15% physical / -10% magic damage taken, armor, stamina, but warlock tanks can be crit.

## Proposal
While Dark Apotheosis is up: -6% chance to be critically hit (all attacks, like Bear / Brewmaster), shown as its own buff
("Demonic Hide", custom spell 910170 (910160 is Spellstride Monk), aura 197, client patch). Number in arpg.conf (`Arpg.Warlock.TankCritReductionPct`).
Owner: the crit passive is all. Code: Character/WarlockTank.cpp (UnitScript on the aura), spell from gen_lob_spells.py, test 79-warlock-tank.
