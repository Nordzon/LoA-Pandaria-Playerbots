# m42-boss-skills design
- `Dungeons/BossSkills`: a real player's update (every 0.5 s) looks for fighting dungeon bosses within 60 yd. One rotation per
  instance, however many bosses fight; two bosses take turns. The target is a random real player in reach and sight.
- Reuses `Monsters/Mechanics` and `Monsters/Lob` with their own hit sizes. Their state is keyed by guid + instance: two copies of a
  dungeon can hold the same creature guid. A boss that stood rooted before the cast stays rooted after it.
- A boss's own cast is never cut off (its script may need it). If it is still casting 3 s after a skill was due it throws the Lob.
- Skipped while the boss can't be attacked, is stunned, evades or rides a vehicle.
- Ground skill hits skip AutoBalance (direct damage). The Lob's pool is a normal damage-over-time effect: the hook returns 1.0 for it.
- Damage floor: `ArpgHooks::InstanceBossMelee`, applied after AutoBalance worked out XP and gold, so rewards don't change. Only the boss
  itself, not what it summons.
- Spell growth: AutoBalance multiplies spells without a scaling class by the health ratio of the two levels, which is the whole level
  step. `ArpgHooks::InstanceCreatureSpell` takes out what `SpellEffectInfo::CalcValue` adds with level (points per level, the
  0.25 x e^(..) formula). Works both ways: monsters scaled down now hit in proportion too. All 5-mans and raids.
