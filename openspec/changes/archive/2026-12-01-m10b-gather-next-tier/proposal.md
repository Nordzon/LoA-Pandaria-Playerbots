# m10b-gather-next-tier

## Why
Owner 2026-12-01: "questing as level 25 in Hillsbrad foothills. The deposits are still copper mostly and the leather I skin
is light leather. So I can't really craft the lv 20 band items. Any way we can rejig this? If mining/herbs are over certain
levels, we also drop 1-4 pieces of higher tier materials (1 tier higher). For leather do the same. So we have the next band
in each area, but we still kinda force the player to move forward."

## Scope
- `arpg_gather_next_tier` (item -> next tier's item, min level): ores (copper -> tin -> iron ... -> ghost iron), leathers
  (light -> medium ... -> exotic, the Workbench leather brackets), herbs (each band's herbs -> the next band's common herb).
- A real player's loot holding such a material also gets `Arpg.Gather.NextTierMin..Max` (1-4) of the next tier once the
  character reaches that tier's level (`min_level`: the next material's Workbench bracket / zone level). One tier only.
- "Over certain levels" read as the character's level (the case: a level-25 character in a copper zone needs bracket-20
  material); the skill gate of the node itself is unchanged.
- Fix: the skinning catch-up list had 33470 (Frostweave Cloth) for Borean Leather (33568).
- `.arpg test nexttier`, GM test 68, unit test.
