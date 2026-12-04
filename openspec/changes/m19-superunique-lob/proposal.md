# m19-superunique-lob: Superuniques throw coloured pools

## Why
Owner 2026-12-04 (after killing Sarkoth in the Valley of Trials, whose Venom Splash lobs a poison pool): add that kind of skill
to every Superunique as a third small skill. The missile has the same air time from any distance, so melee and ranged both get
a chance to dodge, and the pool it leaves comes in different colours with different effects. Movement matters: you must step
out to get rid of the effect.

## Owner decisions (2026-12-04)
- **Lob**: no cast bar, can't be interrupted, thrown at the spot where the target stands; flight time always 2.5 s (owner: 2 s first, then 2.5 s like the small ground skills).
- **Own timer**: every 5-10 s, independent of the small/big cycle; when both are due, the Lob goes first.
- **Six pools**, all the same size (16 yd across = today's big Earthquake circle) and life (10 s):

  | Colour | While inside |
  | --- | --- |
  | green Venom | nature damage over time |
  | red Embers | fire damage over time |
  | blue Frost | frost damage over time, 50% slower (never a root: you must be able to walk out) |
  | purple Shadow | shadow damage over time, silenced |
  | gold Radiance | holy damage over time, "blinded": 50% less chance to hit with attacks and spells (a real blind would stop you leaving and breaks on damage) |
  | storm cloud | nature damage over time, disarmed (weapon stays equipped, only its use and stats are gone) |
- **Damage**: only the damage over time, 10% of maximum health per second, a magic school, so resistances and "less magic
  damage taken" (Spellward, Anti-Magic Shell...) reduce it. No hit at landing.
- **Leaving ends it**: the effect and the ticks stop the moment you step out; stepping back in starts them again.
- **One colour per Superunique**, matching its theme (name / creature type), stable.
- Two pools on the ground at once is fine. Pets take half.
- Visuals: borrowed from existing game spells; sizes within about +/-15% of the target are accepted. The owner picks the look
  of each colour in game (`.arpg lob preview`).

## Scope
- New: `Monsters/Lob.{h,cpp}` (timer, throw, pools, enter/leave scan), `Core/Lob.{h,cpp}` (colour from theme, due check,
  inside test), six missile spells (fixed 2.5 s flight: `SPELL_ATTR9_SPECIAL_DELAY_CALCULATION` + speed 2.5) and six pool
  debuff spells (client patch + server `spell_dbc`), config `Arpg.Lob.*`, commands `.arpg lob preview|throw|info`.
- Changed: `Monsters/Mechanics.cpp` tick calls the Lob first; `build-client-patch.py` reads every `*_spells.json`.
- Not changed: big and small ground skills, their cadence, crowd-control resistance.
