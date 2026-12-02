# q2-tcpp-import: compare (and later import) quest scripts from other TrinityCore forks

## Why
Owner 2026-12-02: ride / launch / vehicle quests keep breaking (Ultrasafe Personnel Launcher, Krom'gar wagon); "could we just
grab the scripts off someone else's core?". Most 1-60 quests are the Cataclysm revamp that MoP kept.

## What (step 1, done)
`modules/mod_arpg/sql/tools/tcpp_ref.py`: The Cataclysm Preservation Project world DB (TDB 434.22011, GPL) as a local SQLite
reference (`build`), and `quest <id>`: every creature the quest uses, ours vs theirs (template AI, spellclick, SmartAI per entry
and per matched spawn, action lists, conditions, vehicle passengers, waypoints). Read-only on both sides.

## Findings (2026-12-02)
- 25839 launcher: TCPP has no spellclick / script at all (ours: click -> credit; our stopgap teleport added in m10-quest-rides).
- 25945 wagon: TCPP has nothing; ours has a 14-row script + 35 waypoints that fails at runtime.
- TCPP smart_scripts 45.8k rows vs ours 53.8k: not a better source for the old-world revamp. TrinityCore master: no C++ or
  recent SQL for either quest (its full TDB not checked).

## Next (needs owner decision)
Import step only if a source proves better for the quests the owner reports; otherwise fix runtime failures in our own scripts.
