## ADDED Requirements

### Requirement: Weapon-blind Death Knight damage follows the weapon
Damage from a Death Knight spell that does not use weapon damage, and from the Death Knight's pets, SHALL be multiplied
by the weapon factor: the main hand's damage % modifier x (normalized weapon damage + attack power part) / (reference
weapon's normalized damage for the Death Knight's level + attack power part), clamped to `Arpg.DeathKnight.WeaponFloorPct` and
`Arpg.DeathKnight.WeaponCapPct`. Heals, absorbs and spells that already use weapon damage SHALL be unchanged.

#### Scenario: Reference weapon
- WHEN a Death Knight with the reference weapon of his level and no weapon damage % casts Death Coil
- THEN it deals the same damage as without this rule

#### Scenario: Better weapon
- WHEN the same Death Knight equips a weapon whose normalized hit is 20% higher
- THEN Death Coil deals 20% more damage, the same gain as Obliterate

#### Scenario: Cruel
- WHEN the weapon carries Cruel (weapon damage +25%)
- THEN Death Coil, disease ticks and Ghoul hits deal 25% more damage

#### Scenario: No double scaling
- WHEN the Death Knight uses Obliterate or Scourge Strike
- THEN their damage is computed as before (weapon damage already counts)
