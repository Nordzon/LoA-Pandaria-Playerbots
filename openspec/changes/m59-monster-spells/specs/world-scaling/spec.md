## ADDED Requirements

### Requirement: Monster spells fit the victim's health
Direct and periodic spells of open-world monsters SHALL do `Arpg.Scale.SpellDamagePct` % of their damage to players and their pets, by the
victim's level. Weapon strikes, spells that hit for a share of the health, and instances SHALL be untouched.

#### Scenario: Level table
- **WHEN** the table says 50% and a monster at the victim's level casts a Fireball
- **THEN** half the damage arrives (test 65b)

#### Scenario: Old spells at the top
- **WHEN** a monster casts a spell that grows by the core's level formula at a level 90 character
- **THEN** it also counts `Arpg.Scale.SpellFormulaPct` % (330 at 90); a spell with a fixed number does not (test 65b)

### Requirement: Raised levels count half for spells
The levels by which scaling puts a monster above both its own level and the victim SHALL count `Arpg.Scale.SpellExtraLevelPct` % of what the
spell grows by.

#### Scenario: Slider at +5
- **WHEN** a 63 is attacked by a monster raised to 68 with the setting at 50
- **THEN** its bolt does about 19% more than at 63, not 42% (unit test `world_spell_factor`, test 65b)

#### Scenario: A monster of a higher own level
- **WHEN** a level 70 monster that is not raised casts at a level 63 character
- **THEN** its spell keeps the whole step (unit test)
