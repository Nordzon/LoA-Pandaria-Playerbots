# m11d-workbench-bracket-levels: every Workbench bracket makes items of its own level

## Why
Owner 2026-12-03: on the Level 10 bracket, Leatherworking helms (Light Leather) came out as item level 35. The base game has
no helms / necklaces below ~21, no shoulders below ~11 (and no plate below 31): `BlankFor` then took the LOWEST real blank,
a higher bracket's item. Owner: "each bracket should have a level-appropriate maximum iLevel ... level 10 bracket 10-15,
level 20 max 25 ... high-tier brackets correctly (base game scaling)".

## Scope
- `gen_blank_bases.py`: for each slot / type / quality, brackets below its lowest real one get level-scaled copies of that
  lowest blank: ItemLevel = the highest original item level of the same armour / weapon type and quality in that bracket
  (else bracket + 5), the two stat lines scaled by the item level ratio (armour / weapon damage follow ItemLevel by DBC).
  Plate stays 40+. 256 new blanks, ids appended (existing ids unchanged). High brackets keep their real items
  (70 = ilvl 115, 80 = 200, 90 = 463+, as the base game).
- Workbench never hands out a higher bracket's item: "not in this bracket" instead.
- Required level unchanged (bracket's first level, shared with drops).
