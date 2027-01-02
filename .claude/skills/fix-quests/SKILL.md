---
name: fix-quests
description: Repeatable quest-fixing pass (tracked in docs/QUEST-FIXES.md, no openspec change) - audit the world DB for quests that cannot be picked up, finished or handed in, fix a batch (missing givers/enders/objects from Wowhead pins + TDB links, dummy-spell kill credit, SmartAI gossip credit), test, commit, push and report. Use when the owner asks to "run the quest fixes", "fix more quests", "do a quest pass" (Pandaria by default, or named zones), especially unattended while he is away.
---

# Quest-fixing pass

One pass = **audit -> pick a batch -> fix in SQL (rarely C++) -> green run -> commit + push -> re-audit -> report**.
Built in the night of 2026-12-09 (q4: broken 161 -> 85, not offered 277 -> 181). Each run should leave the tree green and
PROGRESS current, so the next pass (or the owner) can start from it.

## 0. Before starting
1. Session protocol from CLAUDE.md (CODEMAP, PROGRESS **Now**). Quest passes have **no openspec change folder** and stay out
   of the master spec (owner 2026-12-11): they are tracked in `docs/QUEST-FIXES.md` (rules, credit tools, pass log).
2. Read `docs/OWNER-CHECKS-QUESTS.md`: if the owner reported a spawn floating / underground or a fix not working, fix that first.
3. **Unattended (owner away):** create check-in crons (CLAUDE.md "Autonomous work": every 30 min at :13/:43 + one wrap-up
   before he is back) and run builds/tests only as detached scripts. Owner online as Nordon? Then **do not** restart the
   server (no kicks without asking) - do the audit + SQL + docs, and leave the run for later; note it in PROGRESS.
4. Scope: Pandaria zones by default (`PANDARIA` dict in `audit_quests.py`). Other zones: `--zones <QuestSortID,...>`.

## 1. Audit
```
py -I modules/mod_arpg/sql/tools/audit_quests.py                # -> docs/PANDARIA-QUEST-AUDIT.md
py -I modules/mod_arpg/sql/tools/audit_quests.py --zones 1519,12 --out docs/<NAME>-QUEST-AUDIT.md
```
Read-only (world DB + DBCs). Note the two headline numbers (**broken**, **not offered**) before and after the pass.
"Not offered" quests are mostly Blizzard-cut (Wowhead: "no longer available") - only fix one when Wowhead shows a live giver.
Check them in bulk: `python -I modules/mod_arpg/sql/tools/wowhead_quests.py` (reads the audit's "Not offered" list; TSV: cut/live,
Wowhead giver / hand-in and whether we have them; cached pages; `WH_DELAY=5` if Wowhead answers 403). Already checked 2026-12-09:
see QUEST-BACKLOG "Not offered but live".
Regions: no flag = Pandaria, `--classic`, `--outland`, `--northrend`, `--cata`; class + profession categories and every other
zone (capitals, dungeons, PvP) have their own reports (CLASS-PROF- / OTHER-ZONES- / EVENTS-MISC- / HOLIDAY-OTHER-QUEST-AUDIT.md,
`--zones` lists in `sql/tools/audit_zone_sets.txt`). Strict by default since pass 33 (credit NPCs only an uncast spell would
summon count as missing); `--loose` gives the old, softer view.
Wowhead "cut" ids go into `sql/tools/quest_cut_ids.txt` (audit lists them as Cut, not broken). Wowhead blocks (403) after
~400 pages in a row: batch them, and leave the rest for another night.

**Checks the audit does not do (pass 14/15, 2026-12-12; rerun them each pass, all SQL against the world DB):**
- *Chain push gaps:* `Player::GetNextQuest` pushes `RewardNextQuest` only when the NPC that took the previous quest also
  *starts* the next one. A next quest with no starter anywhere -> link the previous quest's ender as starter (pass 14, 3 live).
- *Locked behind a cut quest:* an offered quest whose `quest_template_addon.PrevQuestID` is cut / unreachable -> drop the lock
  if Wowhead shows none (pass 14: 28126, 24573).
- *NPC flags:* spawned quest starters / enders without npcflag 2 (client hides their quests), or with unit_flags 0x02000000
  NOT_SELECTABLE (cannot be clicked; check `creature.unit_flags` per-spawn overrides too). Compare with the TDB template.
- *DBErrors.log* after each restart (`D:\WoWMoPProject\ServerData\logs`): grep `wrong spawn mask` (our hand spawns in raids /
  dungeons need the map's difficulty mask, copy it from another spawn on that map), `questender`, `objective`, `SmartScript`.
- *TDB links for all zones (pass 17):* quests with no spawned giver / hand-in in our DB whose TDB relation names an NPC
  that is spawned here -> INSERT IGNORE the TDB link (retail still has it = quest is live). Skip flags 0x4000 / 0x400 and,
  for hand-ins, quests nobody can reach. Script: compare `creature_queststarter/ender.tsv` with ours.
- *Factions:* spawned quest NPCs whose template faction is hostile (14 / 16 / 90 ..., or to the side the quest is for) while
  TDB's is friendly (FactionTemplate.dbc hostileMask; pass 16). Skip bosses whose script switches faction.
- *Phases (pass 40):* `py -I modules/mod_arpg/sql/tools/check_spawn_phases.py` lists our spawns (guid >= 9200000 / 9300000)
- *Links in one go (pass 44):* `py -I modules/mod_arpg/sql/tools/check_quest_links.py [tdb|locked|chain]` runs the TDB-links, locked-behind and chain-push-gap checks above. Hostile TDB "starters" are script summons (skip); a new chain link can expose the next gap, so rerun it after each pass that adds starters.
  in areas where spell_area gives a phase aura (e.g. Landfall 59074 = phase 4 after Domination Point / Lion's Landing); a
  phaseMask-1 spawn there is invisible to players on those quests. New hand spawns in such areas: copy the stock spawns' mask
  (or OR in the area phases). Test characters have no phase aura: `.arpg test aura <char> <phase spell>` / `... remove`.
- *Before spawning a "missing" dungeon NPC:* grep the instance script for `UpdateEntry(` - Cataclysm dungeons turn the Horde
  NPC into the Alliance one on entry (the audit knows this now; a missing pair is a one-line `// ARPG:` case, e.g. BRD Seymour).

## 2. Pick a batch (10-20 quests, cheapest kinds first)
| Audit line | Fix | Tool / file |
| --- | --- | --- |
| no quest giver / no hand-in, NPC or object exists nowhere | spawn it from Wowhead map pins | add entry to `CREATURES` / `OBJECTS` in `gen_pandaria_quest_givers.py`, regenerate |
| no giver / hand-in, NPC is spawned but not linked | giver/ender link from TrinityCore TDB | same generator, part 2 (automatic) |
| kill credit only from spell X with no source / dummy quest spell | `arpg_quest_spell_credit` row (spell -> credit, optional cast) | new SQL file, see 3 |
| "speak to NPC" credit monster not spawned | SmartAI on the NPC: event 64 GOSSIP_HELLO -> action 33 KILLEDMONSTER, target 7 invoker | new SQL file (pattern in `2026_12_09_01_...credit.sql` part 2) |
| "explore X" credit bunny missing (credit named after a subzone) | `arpg_quest_area_credit` row (area id from AreaTable.dbc) | new SQL file |
| "fly through / walk up to" a spawned thing | `arpg_quest_pass_credit` row (entry, range, credit, amount, need_objective) | new SQL file |
| "use item X near NPC Y" (item spell has only a script effect) | `arpg_quest_spell_near_credit` row + re-bind `spell_arpg_quest_credit` from both tables | new SQL file |
| "talk to NPC and pick an action" but no gossip menu | custom menu (ids 9102xx), SmartAI 62 GOSSIP_SELECT -> 33 credit, linked 72 close | new SQL file (pattern: pass 2, Ruthers) |
| objective object missing | spawn object (generator `OBJECTS`, or a hand row in our gameobject guid range) | |
| needs a real script (vehicle, event, phasing, duels) | in a timed run: tier 2 (section 2b) once the cheap fixes are gone; else **park it** in `docs/QUEST-BACKLOG.md` | |

Pin spawns: z from `.arpg test height <map> <x> <y>` on the running server (terrain under the pin); hand spawns use creature guids 9200100-199.
Look up facts, don't guess: Wowhead (`wowhead_spawns.py` fetches + caches pins; quest/NPC page via the web-fetch agent),
TDB TSVs (`D:\WoWMoPProject\ServerData\reference\tdb1210\tables\`, made by `tdb_extract.py`), TrinityCore's C++ for the
script logic (`tcpp_ref.py`). Skip anything you would have to invent.

**Hard quests go to `docs/QUEST-BACKLOG.md`** (the ignore list): read it before picking a batch and skip every quest
listed there unless its "Next step" can now be done. Anything you park in this pass (needs a script, a new system, research)
gets a row there: quest id, title, what is missing, why it is hard, the concrete next step. Group quests sharing one system
(e.g. Sunsong farm). The owner tackles these later as their own changes.

## 2b. Use all of the allotted time (owner rule, 2026-12-11)
When the owner gives a time window ("until 8:30"), **all of it goes to fixing quests**. Running out of cheap fixes early is
not a reason to stop. Work down these tiers and only move to the next one when the current one is empty for the zones in scope:
1. **Tier 1: data fixes** from the table above (spawns, links, credit rows, gossip/hello credit, quest-log completion).
2. **Tier 2: simple scripts** for parked quests (`QUEST-BACKLOG`, cheapest first). SmartAI first, since it needs no build:
   - summon the missing NPC or wave when the player talks to someone or clicks something (action 12 SUMMON_CREATURE)
   - short escorts as SmartAI waypoints, or credit on arrival with an area or pass credit
   - an event chain as a few timed SmartAI steps: say, summon, credit
   - an item a script should hand out: gossip option -> action 56 ADD_ITEM, gated by a QUEST_TAKEN condition

   Use small generic C++ in `mod_arpg` only when SmartAI can't do it. Build it so it's reusable (a new `arpg_quest_*`
   table, not one function per quest) and give it a unit test or gmtest.
3. **Tier 3: approximate from online data.** When the real script is too big (vehicles, phasing, multi-stage events),
   read what the quest asks of the player: Wowhead quest page and comments via the web-fetch agent, the TrinityCore C++
   via `tcpp_ref.py`, TDB SmartAI rows. Then build a simpler version with the same goal, same NPCs and same reward,
   e.g. "kill N on foot" instead of a vehicle, "walk to X" instead of a flight scene, a summoned boss instead of a scripted
   battle. Mark each one `APPROX:` in its SQL comment, and list it in OWNER-CHECKS-QUESTS as an approximation with how it differs
   from the real quest.

Pacing: take the cheapest quest first in each tier, keep the check-in crons running until the end, and start the last batch
early enough that its full green run, commit, push and report land before the deadline (allow about one restart + filtered run plus
15 min). Stop only when the deadline is that close, or when every in-scope quest is fixed or truly blocked; for a blocked
one, its backlog row says why.

## 3. Fix
- **Spawns + links:** extend the dicts in `gen_pandaria_quest_givers.py` (`entry: ('<quest> <title> giver/ender <name>', max spawns)`),
  run `python -I modules/mod_arpg/sql/tools/gen_pandaria_quest_givers.py`. It rewrites `2026_12_09_02_arpg_pandaria_quest_givers.sql`
  (idempotent: deletes our guid ranges creature 9200011-99, gameobject 9300002-99 and reinserts). Check each new spawn's comment:
  distance to the z-reference spawn <= 12 yd, otherwise drop it. Ranges full -> widen them in the generator **and** the DELETE.
  **Careful (2026-12-10):** the generator's TDB-link part only links quests that have no giver *in the live DB*, so once its
  file is applied, regenerating drops all its links (and spawns it now sees as present). Check `git diff --stat` after a
  regeneration; if it lost lines, revert it and hand-write the new spawns in the pass's own SQL file using
  `gen_pandaria_quest_givers.pick(kind, entry, limit)` for the spots (hand ranges: creature 9200100-199, gameobject 9300100-199).
- **Dummy-spell credit / SmartAI:** a NEW idempotent file `modules/mod_arpg/sql/world/YYYY_MM_DD_NN_arpg_quest_fixes_<what>.sql`
  (never edit an applied file's meaning). For credit rows: `DELETE ... WHERE spell_id IN (...)`, `INSERT`, then re-bind:
  `DELETE FROM spell_script_names WHERE ScriptName='spell_arpg_quest_credit'; INSERT ... SELECT spell_id, 'spell_arpg_quest_credit' FROM arpg_quest_spell_credit UNION SELECT spell_id, 'spell_arpg_quest_credit' FROM arpg_quest_spell_near_credit;`
  **Always both tables** (2026-12-12 pass 22: the single-table rebind unbound 5 near-credit spells, GM 84 went red).
  Comment every row with quest id + title + what the player does.
- C++ only when no data route exists; follow CLAUDE.md code rules (module first, `// ARPG:` hooks). A new generic credit
  mechanism needs no change folder: add a row to "Credit tools" in `docs/QUEST-FIXES.md`, a test, and a CODEMAP row.
- Python: raw strings for Windows paths / regex (memory: python-path-escapes). Never `.reload quest_template` on the live
  server with bots - restart instead (memory: no-live-quest-reload).

## 4. Test
- Add 1-3 lines per new credit kind to `arpg/tests/84-quest-credit.gmtest`
  (`.arpg test questcredit <char> <quest> <spell>` -> `ok questcredit ... status=N`; `... drop`). Spawns/links have no
  gmtest - the re-audit is their check, plus an OWNER-CHECKS-QUESTS line to look at them in game. A fix that relies on
  clicking or talking to an NPC gets `.arpg test click <char> <entry>` / `.arpg test gossip <char> <entry> [option]` lines
  (pass 52: a menu-only fix never worked in game because the NPC was a vehicle; test the click the player makes).
- Kill tail.exe, back up the owner account (memory: owner-account-backup), then a run of **only the quest files this pass touched**
  (`-Filter 84b-icemist`; owner 2027-01-02: no full suite for quest passes, all `84*` only in a scheduled nightly run with `-Quests`), detached:
  `powershell.exe -NoProfile -Command "Start-Process pwsh -ArgumentList '-NoProfile','-File','D:\WoWMoPProject\LoA-Pandaria-Playerbots\arpg\scripts\rebuild-and-test.ps1','-Force','-Filter','<touched file>' -WindowStyle Minimized"`
  (it applies module SQL via `apply-sql.ps1`; SQL-only change still needs the restart). Watchers per memory watch-servers-up.
  After: `.arpg config set Arpg.Test.RecordEvents 1`.
- A SQL error in `apply-sql` does **not** stop the run (servers start, tests run on the old data): watch for `ERROR` in
  rebuild.log, and wait for the run to finish before relaunching - a second launch while one runs exits without a word.
- Red: fix and rerun (`-TestsOnly -Filter <name>` for one file). Known flakes: 54-bots (stuck Spy -> restart), 77-vows kill steps.

### Lessons from scripted scenes (pass 58, Icemist Village: green tests, broken in game)
- **Assert what the player sees, not that a step ran.** "The king is alive within 100 yd" was green while he stood on his ledge.
  Check the landing spot (`.arpg test npcnear` distance), the look (`feign=`), and that the fight starts.
- **Play every scene twice, and once broken off** (fight, then evade): second-run and reset bugs were half of the owner's reports.
- **Sample positions over time** during the first run (every 2 s) before telling the owner it works.
- SmartAI: jump (action 97) needs target type 1 here, type 8 does nothing. Every summoned or freed actor needs evade rows.
- Respawn: `Arpg.Respawn.MinSeconds` (180) overrides short `spawntimesecs` unless the entry is in `arpg_named_quest_mob`; elite
  corpse time is added on top (action 116 shortens it). A corpse > ~100 yd from every player does not update.
- Quest key / start item used up: say how to get a new one, or hand it out at login with a watcher.
- After one core SmartAI bug, query for other NPCs with the same pattern (the repeated waypoint hit 12 more).

## 5. Finish (every pass, even a small one)
1. Re-run the audit; numbers must not go up. Backlog rows fixed this pass -> move to its "Fixed" section with date.
2. Add a row to the **Pass log** in `docs/QUEST-FIXES.md` (date, pass, what, broken before -> after, commit); one section on top
   of `docs/OWNER-CHECKS-QUESTS.md` (what changed, spawns to eyeball for z, APPROX quests; optional for the owner, never in
   `OWNER-CHECKS.md`); PROGRESS **Now** + one Log line `quest pass: broken A->B, not offered C->D, <what>`; CODEMAP if a tool/file is new.
3. Commit **immediately** after the green run (no waiting for owner checks, nothing to archive): `quests: <what, plain words>`
   + body (quests fixed, tests: "N GM files pass, M unit tests") + `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`;
   `git push origin arpg`. Fill the commit id into the pass-log row with the next commit (never amend). Never commit TDB/Wowhead caches.
4. Unattended: start the next batch, moving down the tiers in 2b. Stop only near the deadline (2b "Pacing"), or when credits
   run out. Then delete your own check-in crons, keep the wrap-up, and stop.
5. Report to the owner: before/after numbers, what is live, what to try in game, what was added to the backlog + questions.
