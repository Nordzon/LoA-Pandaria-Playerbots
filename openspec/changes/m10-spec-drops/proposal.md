# m10-spec-drops: drops weighted toward your spec; heal proc cooldowns

## Why (owner 2026-11-28)
"Will the items drop for healer-specced only? ... Ideally we weight towards in-spec drops, but allow a good margin for
dropping from other specs of the same base class for funsies." -> 65 / 25 / 10 confirmed.
"Yes, we want the cooldown, short though so it's work to maximize the proc chance."

## Scope
- Gear drops (corpse / chest loot, real players): 65 % swapped to an item of the same slot and quality at the loot level with
  the current spec's main stat and the class's armour type (plate/mail from 40 for plate/mail classes), 25 % to another main
  stat of the class (Paladin Str/Int, Monk/Druid/Shaman Agi/Int), 10 % as dropped. `Arpg.Loot.SpecDropPct` / `ClassDropPct`.
  Caster lines (Intellect items) follow naturally.
- Heal procs: per effect cooldown, 500 ms single-target, 1000 ms nova (`Arpg.Affix.HealProcCooldown` / `HealNovaCooldown`);
  chance rolled only when ready, a proc starts the cooldown.
