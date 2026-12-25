# m50-shield-shaman (owner 2026-12-25: "Build as suggested for a shield", with configs)
**Why:** the owner wants to play Enhancement with a shield; how to bring it near dual wield.

**Estimate** (server spell data, reference weapons, one target, no crit / mastery / armour detail; not measured in game), damage in % of dual wield:
| | level 60 | level 90 |
|---|---|---|
| shield today | 82 | 84 |
| + Lava Lash script and Flametongue on the shield | 91 | 94 |
| + Maelstrom x1.8 | 95 | 96 |
| the same with one Cruel against two | 82 | 77 |

**Found:** Lava Lash works without an off-hand weapon (m6), but `spell_sha_lava_lash` returns early then: no Flame Shock spread, no Flametongue 40%, no Searing Flames bonus. It already hits with the full main hand (dual wield: half-damage off hand). Cruel (slot_mask 1) rolls on weapons only; each one raises BOTH hands and they multiply (1.25 x 1.25), while m49 adds them (1.50).

**Built (shield equipped + Mental Quickness, each with a config key):**
1. Lava Lash script falls back to the main hand (spread, bonuses).
2. The shield counts as carrying Flametongue: +7% magic damage and the Lava Lash bonus; a block burns the attacker with the Flametongue hit. No client patch.
3. Maelstrom Weapon procs x1.8.
4. The main weapon's Cruel counts a second time, in place of the off-hand weapon's.
5. m49: several Cruel lines multiply, as on the strikes.
