# q4-pandaria-quests

## Why
Owner 2026-12-09 (overnight task): "look for some quests and scripts we're missing ... mostly the pandaria zones. Start with an
upstream review and merge and take it from there - visiting other MoP implementations for the required quests, looking for
quest NPCs without any script attached and so forth."

## Scope
1. Upstream merge (89 commits on `playerbot`, many quest fixes incl. Pandaria) via `update-upstream.ps1`.
2. Audit tool `modules/mod_arpg/sql/tools/audit_quests.py` -> `docs/PANDARIA-QUEST-AUDIT.md`: per Pandaria quest, can it be
   started / done / handed in with the DB as it is (starters, enders, objective monsters / items / objects, credit spells).
3. Fill data gaps from other implementations, ids being the same across versions: TrinityCore retail TDB (quest starters /
   enders, spawns of objective creatures and objects) for quests that have none here - only rows that point at entries that
   exist here; idempotent SQL `sql/world/2026_12_09_NN_arpg_pandaria_*.sql`.
4. Scripts for what data cannot fix (credit spells without a source, scripted events), Pandaria first, as time allows.
5. Re-run the audit after each step; tests green; commit per step.

## Out of scope
Raids / scenarios / dungeons; Blizzard placeholder quests (FLAG, NOT USED, tracking / unavailable flags).
