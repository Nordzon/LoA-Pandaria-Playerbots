## ADDED Requirements

### Requirement: Vows
A character from `Arpg.Vow.MinLevel` SHALL be able to swear one Vow at the companion: a power that changes how they play
(boon) together with a malus (price). Any class SHALL be able to take any Vow. Switching SHALL be free out of combat with a
`Arpg.Vow.SwitchCooldown` wait between switches. The Vow SHALL persist across logins.

#### Scenario: Swearing a Vow
- WHEN a level-20 character picks Glass Cannon at the companion
- THEN they deal 20% more damage, take 20% more damage, have 15% less maximum health, and carry a Glass Cannon buff

#### Scenario: Switching too soon
- WHEN they pick another Vow within 5 minutes of the last switch
- THEN the companion refuses and says how long is left

#### Scenario: After relog
- WHEN the character logs out and in again
- THEN the same Vow, boon and price are active

### Requirement: Battle Caster
With Battle Caster, auto-attack SHALL keep landing while the character casts or channels, and finishing a cast SHALL NOT
reset the swing timer; spell power and healing SHALL be lowered by the Vow's price.

#### Scenario: Smiting priest with a mace
- WHEN a priest with a mace in melee range casts Smite back to back with auto-attack on
- THEN white hits land on the weapon's swing time during the casts, and Smite / heals are 20% weaker

### Requirement: Weapon splash and ranged chain
Reaver SHALL splash a share of every weapon hit to enemies near the target; Volley SHALL chain ranged weapon hits to a
second enemy; both SHALL lower the damage of the original hit by their price.

#### Scenario: Reaver in a pack
- WHEN a Reaver's weapon hit deals 1000 to a monster with two other monsters within 5 yd
- THEN the target takes 850 and each of the other two takes 35% of the hit

### Requirement: Gunslinger
With Gunslinger, abilities that require a ranged weapon SHALL work with a melee weapon, using its damage, up to
`Arpg.Vow.GunslingerRange` yards (owner 2026-12-04: 8, a melee hunter; with a real ranged weapon the normal range);
Auto Shot SHALL not be available.

#### Scenario: Hunter with a two-hander
- WHEN a hunter with Gunslinger and a two-handed axe casts Arcane Shot at a monster 5 yd away
- THEN the shot fires and its damage comes from the axe

#### Scenario: Out of reach
- WHEN the same hunter casts Arcane Shot at a monster 20 yd away
- THEN the cast fails with "Out of range"

### Requirement: Bloodbound
Bloodbound SHALL heal the character for a share of all damage they deal and SHALL lower healing they receive from others,
potions and regeneration.

#### Scenario: Leeching
- WHEN a Bloodbound character deals 1000 damage
- THEN they are healed for 100, and a 1000 heal from a priest restores 700

### Requirement: Tumbler and Warden
Tumbler SHALL give any class a Dodge Roll (short roll, then a brief speed boost); Warden SHALL give any class a stun skill and
make the crowd control the character applies last longer. Both skills SHALL be removed when the Vow is given up.

#### Scenario: Warrior rolls
- WHEN a Warrior with Tumbler uses Dodge Roll
- THEN they roll a short distance forward and run 40% faster for 3 seconds; the skill is on a 15-second cooldown

#### Scenario: Mage with Warden
- WHEN a Mage with Warden casts Frost Nova
- THEN the root lasts 50% longer, and Shackle stuns a single target for 3 seconds

### Requirement: Zealot heals others only
Zealot SHALL turn 40% of the damage the character deals into healing on the most injured other group member within 40 yards;
it SHALL never heal the character itself (owner 2026-12-04: healing yourself made a character unkillable solo).

#### Scenario: Solo
- WHEN a Hunter with Zealot and no group hits a monster while hurt
- THEN nobody is healed; the Hunter's health does not go up from the hits

#### Scenario: In a group
- WHEN a Priest with Zealot deals 1000 damage and a group member within 40 yards is hurt
- THEN that member (the most injured one besides the Priest) is healed for up to 400
