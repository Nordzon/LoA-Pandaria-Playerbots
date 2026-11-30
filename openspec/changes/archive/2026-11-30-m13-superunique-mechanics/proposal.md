# m13-superunique-mechanics (APPROVED 2026-11-30 22:25 - implementing)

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

## Owner answers (2026-11-30 19:05)
1. 90% of **current** health ("one shots in games suck") - never kills from full.
2. Open: how to tell the player a mechanic is NOT interruptible (see "Telling interrupt from move" below).
3. Open: asked how the game's own movement mechanics work -> ground markers to be settled before any code.
4. Bots take the full hit; companions (loot pet) take 50%.
5. Start as early as possible (level 1).

## Telling interrupt from move (proposal)
- The client already greys out the cast bar and shows a **shield** on it when a cast can't be interrupted (target frame and
  nameplate). Move-only mechanics use a non-interruptible cast; interruptible ones a normal one.
- ArpgUI centre-screen warning in the boss style: "INTERRUPT: <name>!" vs "MOVE: <name>!" with a sound.
- Marker colour by kind if the visuals allow (e.g. one colour for interruptible, another for move-only).

## How the 5.4.8 game does movement mechanics (for the marker decision)
- **Circles on the ground:** spells that leave a persistent ground effect (DynamicObject / AreaTrigger with a spell visual:
  Void Zone, Consecration-style decals, scaled to a radius). This core supports both; MoP area triggers are spheres only.
- **Cones and lines:** in MoP mostly NOT drawn on the ground. The tell is the boss turning to a target + its cast bar +
  a raid-boss emote ("X begins to cast Y!") or Deadly Boss Mods; the hit uses the spell's cone / rectangle targeting.
- Shaped ground decals (cones, rectangles) became common only in later expansions.

## Marker options to settle (spike first: try them in game before any feature code)
A. Native circle decal (spell visual on a DynamicObject / AreaTrigger) for circles; cones / squares / triangles drawn as
   outlines of small circle decals. Real ground art, works for every shape.
B. Search the 5.4.8 client's spell visuals for cone- or line-shaped ground decals and use them where they exist.
C. Circles only on the ground; cones / squares / triangles shown by facing + cast bar + ArpgUI warning (the MoP way).

## Marker review with the owner (2026-11-30 21:15-22:10, `.arpg test marker`)
- **Ground art: Earthquake (61882)** drawn as area triggers. Dynamic objects ignore the radius (fixed art); an area
  trigger's explicit scale resizes it (tiny upstream patch `AreaTrigger::SetArpgOverrides`, set before it is added).
  Rejected: Death and Decay (empty middle), Consecration / Flamestrike (no art), Healing Rain (fine, but healing colours).
- **Shapes from circles:** circle, cone (4 growing circles - "perfect"), square (4), triangle (3), nova (2 rings of small
  circles), new: checkers (5x5, dark cells hit) and X through the mob (small circles). Hit area = the drawn circles.
- **Countdown:** 5 s on the ground (stays where cast, doesn't follow the mob) + an ArpgUI DBM-style countdown with optional
  sounds (our own code, not copied from DBM).
- **End explosion** on every circle, played by an invisible helper casting a cosmetic explosion (area-trigger and
  spot-visual bursts showed nothing; Frost Nova works but is fixed and big). Explosion art does NOT scale, so pick by
  circle size: **60081 "Cosmetic - Explosion" (micro) for small circles, 46419 "Cosmetic - Explosion" for big ones**
  (owner's best candidate so far). Too big: 46225 Huge Explosion, 85172 Cauldron Explosion.
- **Never use 76841** ("Cosmetic - Explosion"): crashed the owner's client (2026-11-30 22:12). Also not it: 70494 (shadow).
- **Targeting (owner 22:09):** mechanics ALWAYS target the player, even while a pet or companion holds aggro - no free
  kiting; ranged characters must position too or (almost) die.
- **Placement (owner 22:09):** every shape spawns on top of the player except the cone: it runs from the Superunique to the
  player (the mob turns/moves and casts) with the end / largest circle on the player (cone length from the distance).
- **Explosion mix** in `.arpg test marker … mix`: 60081 on circles under 4 yd radius, 46419 on bigger ones.
- **Nova (owner 22:18):** solid centre circle radius 4 (catches melee) + the two rings at ~8 and ~16 yd (nova size 18,
  small circles ~1.4 yd); safe bands ~4-6.7 and ~9.5-14.8 yd.
- **Fair hit zones (owner 22:18):** the damage area of every circle is 5% smaller in radius than the drawn circle - no
  hidden hits, pure movement gameplay. (Goes into the spec delta as a requirement with a unit test on the edge.)

## Final design (owner 22:25: "Proceed with implementation and testing")
Every Superunique gets **2 ground mechanics** (one interruptible, one not), **2 targeted skills** from a bigger pool, and
from player level 60 (trinkets) a **5th: a stun of at most 2 s** (3 s left to leave a following AoE).
- Ground mechanic = a real 5 s cast on the Superunique (cast bar): interruptible carrier 24995 "Pyroblast" (dummy only,
  interrupt flags 0xf), non-interruptible carrier 25150 "Molten Rain" (dummy only, no interrupt flags -> shield on the
  cast bar). Cast time forced to `Arpg.Mechanic.CastMs` (5000) by a hook in `Spell::prepare`.
- Markers (Earthquake area triggers, scaled) appear at the cast start and stay put. Interrupted -> markers vanish, no hit.
  Completed (or not interruptible) -> explosion mix on every circle + the hit on everyone inside circles 5% smaller.
- Hit: 90% of current health, straight damage (no reduction); bots the same; the loot companion 50% of that.
- Aim: always the real player (not a pet holding aggro).
- Placement: cone, lane and half-moon run from the Superunique to the player (cone's largest circle on the player);
  nova (with its radius-4 centre circle), X and spiral ring the Superunique; circle, square, triangle, checkers and meteors
  land on the player.
- ArpgUI: DBM-style countdown (5..1), "INTERRUPT <name>!" or "MOVE!" banner, optional sounds; our own code.

## Owner follow-ups after the first play (2026-11-30 23:30-23:55)
- Markers vanish at once when the interruptible cast is interrupted (250 ms checks).
- Interruptible / not is random each time (not alternating).
- Cast time scales with the player: 5.0 s at level 10, 0.2 s faster every 10 levels (3.4 s at 90); base per shape in
  `arpg_mechanic_shape.cast_ms` (0 = `Arpg.Mechanic.CastMs`). Cadence: first 4-8 s into the fight, then every 10-15 s.
