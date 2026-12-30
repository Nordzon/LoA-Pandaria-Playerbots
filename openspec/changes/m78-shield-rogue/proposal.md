# m78-shield-rogue (owner 2026-12-31: "tune the rogue spells to allow being used with a shield")
**Why:** a rogue with a shield loses everything the off hand does: Shiv cannot be cast, the second hits of Mutilate and Killing Spree
vanish, and without off-hand swings there are fewer poisons, no Shadow Blades hits and almost no Combat Potency.

**Built (each part a setting, `Arpg.Rogue.Shield*`):** the main weapon stands in for the off-hand weapon, at off-hand damage.
1. Mutilate, Killing Spree, Shuriken Toss: the off-hand half lands. 2. Shiv works (client patch: the client refused it).
3. Shield strike: a landed main-hand auto attack can add a real off-hand hit (poisons, Combat Potency, Shadow Blades).
4. Cruel: the weapon's and the shield's own lines count, as with two weapons.

**Estimate** (assumed damage shares per spec, not measured), % of dual wield, at 3-8% hit:
| strike chance / damage | Assassination | Combat | Subtlety |
|---|---|---|---|
| none | 87-89 | 85-87 | 90-92 |
| 100 / 100 | 106-109 | 108-111 | 106-109 |
| **50 / 50 (default)** | 95-97 | 93-96 | 95-97 |

A strike on every hit would beat dual wield: two weapons miss 19% more auto attacks, a shield has no such penalty. Hence 50%.
