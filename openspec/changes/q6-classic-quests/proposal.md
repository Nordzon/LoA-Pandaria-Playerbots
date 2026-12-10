# q6-classic-quests

## Why
Owner 2026-12-10 ("Proceed with more quest fixes now please, as I'm going to bed"). The Pandaria audit is down to 11 quests that
lack source data anywhere (q4 pass 6). The owner levels alts in the old world (Lorida at Splintertree, Nordica, Moyrok), and an
audit of the classic / Cataclysm-revamped leveling zones finds 141 broken quests (Felwood 50, Azshara 16, Tanaris 15).

## Scope
1. Audit report `docs/CLASSIC-QUEST-AUDIT.md` (`audit_quests.py --zones <old-world zone ids> --out ...`; the zone list is in
   the tool as `CLASSIC`, with names).
2. Passes like q4 (skill `fix-quests`): cheapest kinds first (giver / ender links from TDB, spawns from Wowhead pins, dummy-spell
   credit, gossip / area / pass / kill credit), simplified versions of scripted scenes, hard ones to `docs/QUEST-BACKLOG.md`.
3. Idempotent SQL `sql/world/YYYY_MM_DD_NN_arpg_classic_quest_fixes_<pass>.sql`, tests in `84-quest-credit.gmtest`.

4. (2026-12-10, after old-world pass 2 left 19 parked) the same for Outland, Northrend and the Cataclysm zones
   (`--outland`, `--northrend`, `--cata` audits; 19 / 27 / 54 broken before any pass).

## Out of scope
Pandaria (q4), dungeons / raids, Blizzard-cut quests.
