# m10d-skin-no-fail: skinning never fails

## Why
Owner 2026-12-03: "My skinning skill sometimes fails, sometimes 3-4 times in a row ... this is just slowing the game down".
The core (Spell::CheckCast, SPELL_EFFECT_SKINNING) rolls a "try again" failure on orange corpses: fail when
required skill > random(skill - 25, skill + 37). Herbs and ore can't fail that way in this core (only lockpicking does).

## Scope
- New hook `ArpgHooks::GatherCanFail` (upstream touch: ArpgHooks.h, Spell.cpp `// ARPG: m10d`); mod_arpg returns false for real
  players while `Arpg.Gather.NoFail = 1` (default). Bots keep the core rule. `.arpg reload` picks the setting up.
- Skill-ups, the catch-up rule (Arpg.Gather.AnySkill) and loot are unchanged.
