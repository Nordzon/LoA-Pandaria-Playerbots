# m43-ground-shapes
**Why:** owner 2026-12-23: red ground zones like newer clients would make it clearer where the safe spots and the pools are.
The owner picked "our own images on copies of the client's projected circle", drawn underneath the effects we have, and wants the
damage to follow the shape once the cast is over.

**What:** the client patch gets 28 flat ground markers (11 shapes in red = move and orange = can be interrupted, 6 Lob pool
colours). Ground skills of Superuniques and dungeon bosses draw one under their (smaller) Earthquake circles, and the hit area is
the drawn outline. Lob pools get an outline in their colour from the throw on.
Switch `Arpg.Mechanic.Shapes`, off until the owner has seen the shapes in game (`.arpg test shape`).

**Not in scope:** animated fill, other spells' ground effects, publishing the patch to friends before the owner's check.
