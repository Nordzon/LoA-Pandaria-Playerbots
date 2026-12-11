# m28-fast-crafting

## Why
Owner 2026-12-11: "we need to reduce the time required to craft with the traditional options. I am smelting copper and have
600 in my bag... this will take years. Make it as fast as possible - 0.1 second or even 0.05 if that will work."
600 x 1.5 s smelting = 15 minutes of watching a cast bar; with 2-4x gathered materials (m-gathering) the stacks are large.

## Scope
- Profession spells that make or change items (create item, random item, enchant, prospecting, milling, disenchanting;
  listed under a primary or secondary profession in SkillLineAbility) cast in `Arpg.Craft.CastMs` (default 50 ms; -1 = normal).
- Class spells and item spells that create items (Conjure Food, Healthstone, ...) are untouched.
- Done in the existing ARPG cast-time hook (Spell::prepare), chained after the Superunique / Vow hooks. No client change: the
  server sends the cast time with the cast start.
- Not changed: the client-side global cooldown of prospecting / milling / disenchanting (1-1.5 s, client DBC); crafting
  spells have none.
