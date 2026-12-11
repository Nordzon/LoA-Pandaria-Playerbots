## MODIFIED Requirements

### Requirement: Pyre
Pyre SHALL make the character's critical hits explode for `Arpg.Vow.PyrePct` (35) percent of the hit on enemies within
`Arpg.Vow.PyreRadius` yards, and its price SHALL be smaller critical hits (170% of the damage instead of 200%), not less
critical strike chance.

#### Scenario: Pyre at level 20
- WHEN a level 20 character with 6% critical strike chance swears Pyre
- THEN the chance stays 6%, its crits deal 170% damage, and each crit hurts enemies within 8 yards for 35% of it

## ADDED Requirements

### Requirement: Vow requirements
A Vow MAY require a resource (`arpg_vow.requires`): 'mana' Vows SHALL be offered to and sworn only by characters whose spec
spends mana; 'no_mana' Vows only by the others. A refused Vow SHALL say why.

#### Scenario: Rogue and a mana Vow
- WHEN a Rogue tries to swear Ascetic
- THEN it is refused with "needs a spec that uses mana" and the companion does not list it

#### Scenario: Death Knight and a cost price
- WHEN a Death Knight swears Echo
- THEN its runic power costs are 25% higher (runes are unchanged)

### Requirement: Spellward
Spellward SHALL reduce magic damage taken by 15% at the price of 10% maximum health.

#### Scenario: Tank takes a fireball
- WHEN a tank with Spellward is hit by a 1000-damage Fire spell
- THEN it takes about 850 damage, and its maximum health is 10% lower

### Requirement: Mana Vows
Ascetic SHALL make spells cost 30% less mana for 15% less damage and healing done; Meditation SHALL give 50% more mana
regeneration for 10% less damage and healing done. Both SHALL require mana.

#### Scenario: Priest with Ascetic
- WHEN a Priest with Ascetic casts a 1000-mana heal
- THEN it costs 700 mana and heals 15% less

### Requirement: Mechanic Vows
Spellstride SHALL let the character cast while moving; Flanker SHALL let "behind the target" abilities work from any side;
Opening Salvo SHALL raise damage to an enemy for `Arpg.Vow.SalvoMs` after the first hit on it and lower it afterwards;
Overdrive SHALL raise rage, energy, focus and runic power gains and rune refresh speed (not for mana specs); Ravenous,
Restless and Chain Reaction SHALL act on the character's killing blows; Soulbond SHALL move part of the damage the
character's pets take onto the character; Charger SHALL teach Charge; Purifier SHALL remove one harmful dispellable effect
every `Arpg.Vow.PurifierMs`; Blood Magic SHALL pay half of a mana cost with health.

#### Scenario: Mage with Spellstride
- WHEN a Mage with Spellstride casts Frostbolt while running
- THEN the cast completes

#### Scenario: Ravenous kill
- WHEN a Warrior with Ravenous kills a monster
- THEN the Warrior is healed for 8% of maximum health and gains 15% of maximum rage

#### Scenario: Chain Reaction
- WHEN a character with Chain Reaction kills a monster with a 1000-damage hit that had 600 health left
- THEN the nearest other enemy within 10 yards takes 400 + 200 damage

### Requirement: Vow window
The companion's Vows option SHALL open the ArpgUI Vow window (slots, tabs per group, boon and price per Vow, greyed with the
reason when not allowed, Swear / Give up); the gossip pages SHALL remain as a fallback.

#### Scenario: Rogue opens the window
- WHEN a Rogue picks "Vows" at the companion
- THEN the window opens, the Mana tab shows Ascetic greyed with "needs a spec that uses mana", and Swear is disabled for it

### Requirement: Mender Vow
The Mender Vow (44) SHALL keep a healer follower at the character's level that heals the lowest of the character, the group and
their pets under Arpg.Vow.MenderHealBelowPct (out of combat Arpg.Vow.MenderHealOocBelowPct) with a big heal, puts a heal over
time on the lowest under Arpg.Vow.MenderHotBelowPct that has none, keeps one DoT on
up to Arpg.Vow.MenderDotTargets enemies fighting them and bolts the target from range, all paid from its own mana; damage SHALL
only be cast while Arpg.Vow.MenderDamageReserve mana stays left. Price: -25% maximum health; after a death only Summon Mender brings it back.

#### Scenario: a little hurt
- WHEN a character with the Mender drops to 75% health
- THEN the Mender puts its heal over time on the character, not the big heal

#### Scenario: hurt owner
- WHEN a character with the Mender drops to 30% health
- THEN the Mender casts its heal on the character

#### Scenario: no mana
- WHEN the Mender's mana is below the heal's cost
- THEN it does not heal

#### Scenario: fight
- WHEN a pack attacks the character
- THEN the Mender puts its DoT on an attacker and then bolts it
