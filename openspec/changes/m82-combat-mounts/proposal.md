# m82-combat-mounts
Why: owner 2027-01-01: allow mounting in combat, subject to being interrupted. Open world: ground and flying mounts. Dungeons: ground mounts, as today.

Scope: mount spells lose "not in combat" on the server (in memory, `Character/IndoorMounts`) and on the client (`build-client-patch.py`). The interrupt rules
stay Blizzard's: a direct hit cancels most mount casts, moving cancels them, DoT ticks do not. One hook in `Spell::CheckCast` keeps the exceptions:
flying mounts in dungeons / raids, all mounts in battlegrounds. Settings `Arpg.Mount.InCombat`, `Arpg.Mount.InCombatDungeon`.
Not in scope: druid flight forms (not mounts).
