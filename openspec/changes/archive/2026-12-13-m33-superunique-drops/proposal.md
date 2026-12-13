# m33-superunique-drops

## Why
Owner 2026-12-13: "I just want to make sure we get 3 items. You can keep purple at 1% Level 1, up to 5% at 90. Blues can
stay the same as today. Uniques separately is cool." Today a Superunique kill gives 3 rolls of green / blue / own Unique
(no purple, no essences); the owner has never seen a Unique drop and asked for one isolated level-45 check.

## Scope
- Superunique share = 3 item rolls on green / blue / purple: 1:90/9/1, 50:82/15/3, 90:75/20/5 (blue as today, purple 1 -> 5%,
  green the rest). Every roll gives an item (purple -> blue -> green fallback when no base exists at the level).
- The Unique becomes a separate bonus roll per share, today's Unique rates: 1:1, 50:5, 90:10 (own Unique, else a random one).
- Salvaged Essences per share: EssencesAtLevel1 (1) to EssencesAtLevel90 (3), linear (owner: "1 to 3 essences").
- One catalyst per share, tier by level (owner: "a scaling drop rate % spread between Lesser and Greater and etc."):
  lesser/greater/grand 1:100/0/0, 30:60/40/0, 60:20/50/30, 90:0/40/60 (`Arpg.Superunique.CatalystTable`).
- Drop tables gain an optional 4th column (epic); Champions keep their 3-column table.
- GM test: a level 45 kill with the Unique bonus forced gives 3 items + the Unique base, and the pickup becomes the Unique.

Out of scope: Champion drops, potions (Superunique potion stays 100%), corpse gold / stock loot.
