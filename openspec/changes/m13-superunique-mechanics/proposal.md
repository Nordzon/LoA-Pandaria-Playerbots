# m13-superunique-mechanics (DRAFT - needs the owner's answers before code)

## Why
Owner 2026-11-30 (queued after crafting): Superuniques get a real ability pool plus telegraphed ground mechanics -
circles, cones, squares and triangles, two per Unique; a hit takes 90% of health, can't be reduced, scales off the
player's max health; the answer is "interrupt or move".

## Today
`arpg_superunique_ability`: 2 kits (brute, caster), 4 stock spells each (Cleave, Thunder Clap, Frostbolt, Shadow Bolt /
Fireball, Fire Blast, Cone of Cold, Lightning Bolt), damage as % of max health, unlocked by player level, cast on a timer by
the Superuniques tick.

## Proposed design
1. **Ability pool:** more kits (e.g. brute, caster, beast, undead, elemental, demon - picked by creature family/type), 4-6
   stock spells each, still % of max health and level-gated, so every Superunique feels different.
2. **Ground mechanics (two per Superunique, picked at spawn from the four shapes, stored per Superunique):**
   - The Superunique starts a long cast (2.5-3 s, interruptible, shown on its cast bar and the ArpgUI alert).
   - The area is marked on the ground for the whole cast. The client has no shaped decals, so a shape is drawn with small
     ground markers (invisible trigger creatures carrying a ground visual) along its outline: circle = ring around a
     point (at the target), cone = fan in front of the Superunique, square = square centred on the target, triangle =
     wedge with its tip at the Superunique. The server tests the hit by geometry when the cast completes (no spell areas
     needed), so any shape and size works.
   - **Interrupted** -> nothing happens (markers vanish). **Completed** -> everyone inside takes the hit, outside nothing.
   - The hit is "true" damage (no armour / resistances / absorbs / damage reduction), dealt directly.
   - Sizes, cast time, cooldown in `arpg_superunique_mechanic` (shape, size, cast_ms, every_ms, damage_pct).
3. **Bots:** party bots don't understand the markers; they would take the hit too (option: bots ignore the hit).

## Questions for the owner
1. **The 90% hit:** 90% of the player's *current* health (never kills from full, punishes a second hit) or 90% of *max*
   health (two hits kill)? "scaling off player max health" suggests max - which do you want?
2. **Interrupt AND move?** Every mechanic interruptible, or some only dodgeable (e.g. circles/squares interruptible,
   cones/triangles move-only)?
3. **Markers:** OK with outlines of small glowing ground markers (the closest the 5.4.8 client can show), or prefer a
   simpler "red circle around the area" for every shape?
4. **Bots / companion:** should party bots and pets take the hit (they will stand in it), or be immune?
5. **From which level** do the mechanics start (e.g. player level 10+, so the starting zones stay gentle)?
