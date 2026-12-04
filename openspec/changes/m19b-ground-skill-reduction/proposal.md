# m19b-ground-skill-reduction: defensive cooldowns soften Superunique ground skills

## Why
Owner 2026-12-04: "allow players some leniency" - the big (90% of current health) and small (50% of maximum health) ground
skills ignored every defensive cooldown. Now the hit is a damage number first, then reduced by the hero's "damage taken"
effects, then taken from the health pool. "We will balance as I go along."

## Rule
hit = base x (product of the target's damage-taken-% effects that cover physical damage: general ones such as Shield Wall,
Barkskin, Pain Suppression, Icebound Fortitude, Defensive Stance, and physical-only ones). Owner's example: 1000 health,
big skill 900, -20% overall and -20% physical -> 720 -> 576. Effects that raise damage taken (Glass Cannon) count too; a big
skill still never kills (at most health - 1). Pets the same. Switch: `Arpg.Mechanic.Reduction` (1).

## Scope
`Core/Mechanics` ReducedHit + unit test; `Monsters/Mechanics.cpp` Finish; setting + conf. The Lob pools (m19) already go
through the normal damage-over-time path (resistances, magic reduction).
