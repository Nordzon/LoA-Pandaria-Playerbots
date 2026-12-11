# Vows - what is in the game

Vows are powers with a price, sworn at your companion (main menu > **Vows (powers with a price)** opens the **Vow window**:
both slots, tabs General / Healer / Damage over time / Mana / Mechanics, boon and price of each Vow, greyed with the reason when
your spec can't take it; `/vows` opens it too. Without the ArpgUI add-on the companion's pages still work).
Any class can take any Vow. Slot 1 opens at level 20, slot 2 at level 80 (same list, not the same Vow twice).
Switching is free out of combat; the wait between switches is `Arpg.Vow.SwitchCooldown` (0 for now). Without a Vow, your
companion reminds you about once a minute. Each Vow shows as its own buff (name, icon, tooltip with boon and price).
Skills a Vow teaches cost nothing and only have a cooldown; you lose them when you give the Vow up (unless your class has them).

All numbers are starting points (tuning comes later through monster numbers): Vow rows in the `arpg_vow` table, mechanic
numbers in `arpg.conf` (`Arpg.Vow.*`).

| # | Vow | Boon | Price | Icon |
| --- | --- | --- | --- | --- |
| 1 | **Battle Caster** | your weapon keeps swinging while you cast or channel, and casts no longer reset the swing; +20% physical damage | -20% spell damage and healing done | Holy Fire |
| 2 | **Glass Cannon** | +20% damage done | +20% damage taken, -15% maximum health | siege cannon |
| 3 | **Juggernaut** | +30% armor, crowd control on you lasts half as long | -20% damage done, -10% movement speed | bull rush |
| 4 | **Reaver** | your weapon hits (melee and shots) splash 35% of their damage to enemies within 5 yards of the target (up to 5) | -15% damage to the main target | Whirlwind |
| 5 | **Volley** | ranged hits and shots chain to a second enemy within 10 yards for 40% | -15% damage done, -10% movement speed | moon glaive |
| 6 | **Gunslinger** | abilities that need a bow, gun or crossbow (all Hunter shots) work with your melee weapon and use its damage, but then reach only 8 yards (`Arpg.Vow.GunslingerRange`); Auto Shot excluded | -15% haste | rifle |
| 7 | **Bloodbound** | 10% of all damage you deal heals you | heals from others restore 30% less (your own heals, potions and leech are untouched) | soul leech |
| 8 | **Tumbler** | skill **Roll** for any class: a short roll (half the Monk's), then **Tumbler's Burst** +40% movement speed for 3 seconds | -10% maximum health | Roll |
| 9 | **Warden** | skill **Shackle** (Hammer of Justice) for any class: 3-second stun; every stun, root, snare and fear you cast lasts 50% longer | -15% damage done | Hammer of Justice |
| 10 | **Arcing** | your single-target damage spells arc to a second enemy within 10 yards for 40% | -15% spell damage | Chain Lightning |
| 11 | **Executioner** | +30% damage to enemies below 30% health | -15% damage to enemies above 30% health | Decisive Strike |
| 12 | **Pyre** | your critical hits explode for 35% of the hit on enemies within 8 yards | your critical hits deal 170% damage instead of 200% | self-destruct |
| 13 | **Momentum** | every second you keep moving: +5% damage, up to +25% | the bonus fades after 2 seconds standing still; standing still costs 10% damage | Dash |
| 14 | **Unstoppable** | immune to snares and roots | -15% maximum health, -10% damage done | Divine Shield |
| 15 | **Packleader** | your pets, guardians and totems deal 50% more damage | -25% damage done by you | Beast Call |
| 16 | **Echo** | your damage spells have a 15% chance to strike again for 50% of their damage | +25% mana, rage, energy, focus and runic power cost | Arcane Potency |
| 29 | **Spellward** | -15% magic damage taken | -10% maximum health | Anti-Magic Shell |
| 17 | **Phalanx** | +10% block chance; blocked attacks strike back for 50% of the blocked damage | -20% movement speed | Shield Mastery |

### Mana Vows (only for specs that spend mana: not Warrior, Rogue, Hunter, Death Knight, Feral, Guardian, Brewmaster, Windwalker)
| # | Vow | Boon | Price | Icon |
| --- | --- | --- | --- | --- |
| 30 | **Ascetic** | your spells cost 30% less mana | -15% damage and healing done | Innervate |
| 31 | **Meditation** | +50% mana regeneration | -10% damage and healing done | Evocation |
| 42 | **Blood Magic** | your spells cost half the mana | the other half is paid with health (2 health per mana) | Life Tap |

"Cost" prices (Echo, Sanctuary, Fester) raise every spent resource: Death Knights pay more runic power (runes stay as they are).

### Mechanic Vows (each answers a weakness MoP-era guides name for some classes)
| # | Vow | Boon | Price | Answers |
| --- | --- | --- | --- | --- |
| 32 | **Spellstride** | you can cast while moving | -15% spell damage and healing done | casters stuck in place |
| 33 | **Flanker** | "must be behind the target" abilities work from any side | -10% damage done | solo Rogues / Ferals (monsters face you) |
| 34 | **Opening Salvo** | +40% damage to an enemy for 5 s after your first hit on it (a DoT cast then keeps it) | -10% to it afterwards | slow ramp-up |
| 35 | **Overdrive** (not for mana specs) | +30% rage, energy, focus, runic power; runes refresh 30% faster | +15% damage taken | resource starvation |
| 36 | **Ravenous** | every kill heals 8% max health, refunds 15% of your main resource | -10% maximum health | no self-healing |
| 37 | **Soulbond** | your pets and guardians take 60% less damage | you take 30% of what they would have taken | pets dying to AoE |
| 38 | **Restless** | every kill takes 3 s off your cooldowns of 30 s or more | -10% damage done | long cooldowns in short fights |
| 39 | **Chain Reaction** | a kill sends the overkill + 20% of the killing blow to the nearest enemy within 10 yd | -10% damage to elites and bosses | single-target specs in packs |
| 40 | **Charger** | skill Charge for any class | -10% maximum health | no gap closer |
| 41 | **Purifier** | every 8 s one harmful magic / curse / poison / disease on you is removed | -10% healing received | no self-dispel |
| 43 | **Bodyguard** | a Voidwalker-like follower at your level: taunts what attacks you / your group, Torment on energy | -25% maximum health; Summon Bodyguard (8 s, 30% resource) after it dies | no tank |
| 44 | **Mender** | a healer follower at your level: Renew early (under 85%), Greater Heal on the lowest of you / group / pets (under 60%), Shadow Word: Pain + Holy Smite only while 70 of its 100 mana stays left | -25% maximum health; Summon Mender (8 s, 30% resource) after it dies | no healer (DPS in hard content) |

### Healer Vows
| # | Vow | Boon | Price | Icon |
| --- | --- | --- | --- | --- |
| 18 | **Martyr's Oath** | +30% healing on others | -50% healing on yourself | Seal of Sacrifice |
| 19 | **Sanctuary** | your heals on others also heal allies (your group) within 8 yards of them for 25% | +20% mana, rage, energy, focus and runic power cost | Prayer of Healing |
| 20 | **Overflow** | overhealing becomes an absorb shield (**Overflow Shield**) on the target, up to 30% of its maximum health, 10 seconds | -15% healing done | Power Word: Shield |
| 21 | **Zealot** | 40% of the damage you deal heals the most injured other group member within 40 yards (never you; solo it does nothing) | -20% healing done | Atonement |
| 22 | **Guardian Angel** | once every 2 minutes, a group member (or you) who would die is saved at 20% health | -10% maximum health, -10% healing done | Guardian Spirit |
| 23 | **Field Medic** | every 10 seconds your next heal is instant | -20% spell damage | Flash Heal |

### Damage-over-time Vows
| # | Vow | Boon | Price | Icon |
| --- | --- | --- | --- | --- |
| 24 | **Withering** | your damage over time deals 40% more | -30% direct damage | Curse of Mannoroth |
| 25 | **Lingering** | your damage-over-time effects last 50% longer | -15% haste | Shadow Word: Pain |
| 26 | **Contagion** | every tick of your damage over time splashes 20% to enemies within 5 yards | your damage-over-time effects last 20% shorter | Plague Cloud |
| 27 | **Fester** | every tick of your damage over time has a 15% chance to strike twice | +20% mana, rage, energy, focus and runic power cost | disease |
| 28 | **Plaguebearer** | when an enemy dies with your damage over time on it, it spreads (remaining time) to 2 enemies nearby | -15% direct damage | Creeping Plague |

Notes: Momentum, Phalanx, Packleader, Sanctuary, Guardian Angel and Field Medic are tested for their buff and flags; their
behaviour (moving, blocking, pets, group heals, saves, instant heals) is best checked in play. Volley needs a ranged weapon or shots.

## Bots
Bots swear Vows too, once per slot: tanks Juggernaut; healers Martyr's Oath or Sanctuary; melee Glass Cannon, Reaver or
Executioner; hunters Glass Cannon, Volley or Executioner; casters Glass Cannon, Arcing or Echo (`Arpg.Vow.Bot*`).

## More
Details and numbers: `openspec/changes/m17-vows/proposal.md`.
