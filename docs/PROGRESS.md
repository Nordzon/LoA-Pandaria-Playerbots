# Progress

The single source of truth for where work stands. Every session starts by reading **Now** and ends by
updating **Now** and adding a **Log** line. If this file and memory disagree, this file wins.

## Now
- **NOW (2026-12-03 20:10) q3-vehicle-quests live + committed** (full run ALL OK 20:09, 48 GM files). **Active: m11e-workstations** (companion stations + tools) written, NOT built: needs owner's go for rebuild + restart. **Next:** rebuild-and-test -Force -> ALL OK -> commit; OWNER-CHECKS AS, AT.
- **NOW (2026-12-03 19:39) q3-vehicle-quests second sweep done (DB only, applied, NOT live until a world restart).** + `2026_12_03_03_arpg_vehicle_quests_2.sql` (TCPP click port, 24939, 26708, ride credits) and regenerated `2026_11_29_01_arpg_quest_rides.sql` (26074/26077 flights, 25120/25652 teleports). Not fixed: Be Raptor, TH Horde-intro zeppelins. **Next:** owner's go -> backup + restart -> commit; OWNER-CHECKS AS.
- **NOW (2026-12-03 18:50) active change q3-vehicle-quests (DB only, applied to the world DB, NOT live until a world restart).** Fixed 26082 To Battlescar! (Demolisher on accept / Grebo gossip), 26649 Drive-By Piracy (Oarsman boat), 26697 Final Voyage of the Brashtide (Kebok wind rider, handbomb credit, fleet mask 3) - `2026_12_03_02_arpg_vehicle_quests.sql`; survey method in the proposal + playbook section 7. **Next:** owner's go -> backup + restart-world (or full run) -> commit; OWNER-CHECKS AS.
- **NOW (2026-12-03 14:13) no build pending.** m11d-workbench-bracket-levels live + committed (256 level-scaled blanks, Workbench never gives a higher bracket). **Next:** OWNER-CHECKS AR/AQ/AP/AO/AN/AM; archive changes after checks.
- **NOW (2026-12-03 13:15) no build pending.** Live + committed: m10d skinning no-fail, c2 task 8 damaging spells start the swing (Arpg.Combat.SpellStartsAttack). Krom'gar 26058 done. **Next:** OWNER-CHECKS AQ/AP/AO/AN/AM; next lost-auto-attack break -> swingreset plan (00:45 entry).
- **NOW (2026-12-03 11:55) m10d-skin-no-fail live** (full run ALL OK 11:54, committed). c2-swing-log task 8 (damaging spells start the swing, Arpg.Combat.SpellStartsAttack) written, NOT built - waiting for owner OK to rebuild. Older note: m10d (was: code written, NOT built): hook GatherCanFail skips the core's orange skinning "try again" roll for real players (Arpg.Gather.NoFail = 1). **Next:** owner OK to restart -> `rebuild-and-test.ps1 -Force` -> ALL OK -> commit; OWNER-CHECKS AP. Krom'gar 26058 done (playbook docs/QUEST-FIX-PLAYBOOK.md).
- **NOW (2026-12-03 07:50) active change m16-map-zone-levels** (client add-on only, installed): world map shows our zone ranges (hover, continent labels, zone line). **Next:** owner restarts the client and runs OWNER-CHECKS AO, then merge the world-scaling delta and archive. c2-swing-log still waiting for the next auto-attack break (swingreset plan in the 00:45 entry).
- **NOW (2026-12-03 00:45) c2-swing-log: lead found.** Breaks 23:17 and 00:06 both = swing refusals (SMSG_ATTACK_SWING_ERROR NOT_IN_RANGE / BAD_FACING) then the target dies to spells with no white hit landed in between -> client never sends CMSG_ATTACKSWING again (00:06: fleeing Dark Iron Spy 6123, "Flee For Assist" at 15%). Dumps: flight/Moyrok-20261203-000700.txt (manual, after break), -000810.txt (auto, workaround fired). Workaround fires correctly now (600 ms wait). **Next:** owner repro (Icy Touch at range + /startattack while far, kill with spells) -> if confirmed: on victim death after an unresolved swing error, send the client SMSG_CANCEL_COMBAT (or similar reset). Uncommitted: AbilityAttack 600 ms + swing_error/phase logging (smoke test only) -> full run then commit.
- **NOW (2026-12-02 23:50) c2-swing-log, waiting for the bug.** Live (smoke test only, NOT yet committed): AbilityAttack waits 600 ms after a melee strike (client sends CMSG_ATTACKSWING just after the cast), only own strikes in melee range; logger also logs every SMSG_ATTACK_SWING_ERROR (code, dist, facing, phases) and SMSG_SET_PHASE_SHIFT (bytes). Ruled out tonight: phase 169 (client lacks it all session and attacks work; fix written and reverted), hotfix cache, add-ons. Break at 23:17: last CMSG_ATTACKSWING 23:17:03 then none (dump Moyrok-20261202-231918.txt). **Next:** owner reports the next break -> `.arpg test flightdump Moyrok` (auto dump on a real server-started swing), read the swing_error/phase lines before it; full run then commit the two uncommitted files.
- **NOW (2026-12-02 23:02) active changes c2-swing-log, m2e-lootpet-respawn.** Live (full run ALL OK 23:01, committed): melee abilities start the swing server-side (workaround), companion loots respawned mobs, attack logger + flight recorder on (live arpg.conf Arpg.Test.SwingLog = 1). Root cause of lost auto-attack still open: client stops sending CMSG_ATTACKSWING (server clean), Death Grip unlocks per mob. **Next:** owner plays; first server-started swing auto-dumps <LogsDir>/flight/Moyrok-*.txt -> read packets before the trigger (watch SMSG_SET_PROFICIENCY after level-ups). OWNER-CHECKS AN (companion), AM (queue box).
- **NOW (2026-12-02 21:50) active change c2-swing-log.** "?" custom items SOLVED: client cache (Cache\ADB\enUS\Item*.adb) had lost our hotfix records and only re-asks for rows dated newer than its cache -> re-stamped hotfix_data, new last SQL file 2026_12_02_02_arpg_hotfix_restamp.sql re-stamps on every apply. restart-world.ps1 now starts authserver only after the world is up + 60 s. Logger now off by default (not even registered); live arpg.conf has Arpg.Test.SwingLog = 1 (needs a world restart, waiting for owner OK). **Next:** restart, rerun 52-bot-affixes alone (failed once: bot without an affixed copy), commit; then catch lost auto-attack with the logger (likely the same cache issue: custom weapon in main hand).
- **NOW (2026-12-02 19:56) active change c2-swing-log.** Moyrok (DK 9) cannot start auto-attack on any mob (right-click, /startattack: no error; client says UnitCanAttack=1, IsUsableSpell(6603)=1); Death Grip restores it for that mob only. Server snapshot clean. Rebuild + restart (-Force, owner agreed) started 19:56 to get `[ARPG] swing` lines. **Next:** owner /startattack a boar, read the `[ARPG] swing ... recv CMSG_ATTACKSWING` line in Server.log -> the failing check -> fix.
- **NOW (2026-12-02 19:20)** m10-unique-alert reopened for the owner's queue box options (UniqueAlert.lua, installed in the client; no server change). **Next:** owner runs OWNER-CHECKS AM, then merge the delta into openspec/specs/monsters and archive m10-unique-alert. Still open: AJ, O.
- **NOW (2026-12-02 13:42)** launcher 25839 teleport live (full run 47/48, 10-world-scaling flaky - Blackrock Spy dead at probe time - passed on rerun); Moyrok 25839 reset. q2-tcpp-import: tcpp_ref.py compares quests with the Cataclysm Preservation Project DB - for 25839/25945 TCPP has nothing (ours is ahead). **Next:** OWNER-CHECKS AJ (owner tests on his Pandaren), O (older rides); per reported broken ride: compare with tcpp_ref, then fix our own script.
- **NOW (2026-12-02 09:30) active change m10-quest-arrow** (client add-on only): ArpgUI QuestArrow.lua written + installed. **Next:** owner restarts the client and runs OWNER-CHECKS AK; then archive. Camera over-the-shoulder idea dropped (owner: no exe reverse-engineering).
- **NOW (2026-12-02 08:58) no active change.** c1-cinematic-and-riders live + pushed (cutscene camera fix, floating gnome riders, ground-only Superunique spots). **Next:** owner checks AJ (cutscenes/auto-attack, Stonetalon), AI (Saurboz), AH (loot pet); crash minidumps once owner runs enable-crashdumps.ps1 as admin.
- **NOW (2026-12-02 00:10) no active change.** Upstream sync (20 commits, tag pre-sync-20261201-223913) + m2d-lootpet-scan
  + XP rates back to 1.0 (owner: vanilla-like) - one full run ALL OK 00:09 (first build OOM'd after killing a build; retry fine;
  10-world-scaling failed once, probe creature absent, passed on rerun). Chain rewards + gather data regenerated: unchanged.
  Committed, pushed. **Next:** OWNER-CHECKS AH/AG/AF...; monk auto-attack loss: owner runs `gm.ps1 ".arpg test unitstate <monk>"`
  while stuck. Open idea: kill XP from the mob's original level (owner to decide after trying 1.0).
- **NOW (2026-12-01 17:05) no active change.** m10c-gather-no-holiday DONE: GatherMate2 data drops holiday spawns
  (3,367, mostly Noblegarden eggs) and deletes earlier-imported ones; addon reinstalled, owner just `/reload`s.
  Committed, pushed, archived. **Next:** OWNER-CHECKS AG/AF/AE/AD/AC/AB/AA/Z.
- **NOW (2026-12-01 16:50) no active change.** m2c-lootpet-return DONE: the loot companion walks back beside the player after
  its last corpse (it sat on corpses, blocking quest loot). Full run all pass except 34 (anchor `$` in the new check; fixed,
  34 alone ALL OK). Committed, pushed, archived. **Next:** OWNER-CHECKS AF/AE/AD/AC/AB/AA/Z.
- **NOW (2026-12-01 15:35) no active change.** m15b-dk-pandaren-start DONE: Pandaren DKs get the Warrior's Wandering Isle
  start (30045 via create-cast, sword removed, 30038 open to DKs; create spells re-cast after the outfit swap). Full run
  ALL OK 15:28, test-dk ALL OK (no crash this time), committed, pushed, archived. **Next:** OWNER-CHECKS AE/AD/AC/AB/AA/Z.
- **NOW (2026-12-01 15:10) no active change.** m14b-chain-and-dk-fixes DONE: chain blues need 5+ own quests (1,211 -> 399
  ends), DK blanks mail before 40 (daggers came from the plate fallback), early DK spells/auras (Frost Presence create-cast)
  removed at login / level change. Full run ALL OK 14:58, test-dk ALL OK (2nd run), committed, pushed, archived.
  **Open:** worldserver crash 14:59:43 during the first test-dk run (core: Map::RemoveFromMap<Creature> -> shared-vision
  player dangling, Wandering Isle, seconds after the headless hold was killed and Arpgdk erased); not reproduced on rerun.
  Watch for it; if it repeats, test-dk should log out cleanly before `.character erase`. **Next:** OWNER-CHECKS AD/AC/AB/AA/Z.
- **NOW (2026-12-01 13:10) no active change.** m15-death-knight-level-one DONE: full run ALL OK + test-dk.ps1 ALL OK
  (3 starts), client patch installed, committed, pushed, archived. Fixed during tests: outfit swap moved to first login (the
  core saves before its create hook), quest-taught spells (Death Gate, Runeforging, runes) taught by level. **Next:**
  OWNER-CHECKS AC / AB / AA / Z (full client restart). Extra scripts per TESTING.md 2b.
- **NOW (2026-12-01 11:10) no active change.** m11c-workbench-brackets + m10b-gather-next-tier DONE: full run 10:45 all
  pass except 59 (used shrine still seen right after use - timing; 1 s wait added, 59 alone OK), committed, pushed,
  archived. Also fixed: test interrupt targets the Superunique running a mechanic. **Next:** OWNER-CHECKS AB / AA / Z
  (full client restart for Workbench.lua).
- **NOW (2026-12-01 08:55) no active change.** m14-quest-chain-rewards DONE: ALL OK (full run incl. 74, 134 unit tests),
  committed, pushed, archived. Fixed on the way: forced mechanic refused mid pool-skill cast (test 73). **Next:** owner
  OWNER-CHECKS Z (quest chains) + Y (shrines). Owner confirmed both m14 interpretations (other 81+ chain ends blue; "80+" = 81+).
- **NOW (2026-11-30 23:30) no active change.** m13-superunique-mechanics DONE: full run 45/46 + 73 alone OK after fixes
  (root during the cast - carrier interrupt flags include movement; completion = still casting 0.3 s before the end;
  square/triangle circles enlarged so the 95% hit zone covers the middle; Mechanics.cpp M() returned a reference into the
  copy sArpgConfig.Get() returns - dangling). Committed, pushed, archived. Owner: full client restart (Mechanics.lua),
  OWNER-CHECKS X. **Next:** owner feedback on mechanics in play (timings in Arpg.Mechanic.*); open: Unique corpse in queue.
- **NOW (2026-11-30 19:02) no active change.** Done today: m11-crafting (Workbench, Imbue, catalysts by choice, supplies),
  m11b-exchange-costs (essence prices x3), m12-drop-tables (one item per Champion/Superunique kill from the level table, no
  bad-luck counter) - all green, committed, pushed, archived. Owner: full client restart for Imbue.lua; OWNER-CHECKS V + W.
  **Next:** m13 Superunique ability pool + telegraphed ground mechanics - DRAFT, owner answers recorded in
  `openspec/changes/m13-superunique-mechanics/proposal.md`; settle ground markers (A/B/C) before any code. Open: Unique corpse back in the alert
  queue (event recording: `.arpg config set Arpg.Test.RecordEvents 1` after each run's reset).
- **NOW (2026-11-30 07:40, owner playing):** shield fix + filter presets live, pushed. `.arpg test events` 120-line change
  built at the next rebuild (fixes the 68 flake). **Next:** OWNER-CHECKS K-S.
- **(earlier) NOW (2026-11-29 23:15, owner playing Nordica/Lorida):** no-soulbound live + client patch installed; full run 43/44 + 69
  alone OK; pushed. **Next:** OWNER-CHECKS K-S; Unique-corpse-in-queue report pending (event recording on). Note for the
  owner: tests switch Champion camps / squares off server-wide while they run (offer: keep tests off the live world).
- **(earlier) NOW (2026-11-29 20:45, owner playing Morda):** m10-unique-alert v3 done, ALL OK 44, pushed. **Next:** OWNER-CHECKS K-P;
  "of Speed" mounted + stacking done (core hook SpeedMultiplier), ALL OK 44 21:54, pushed.
- **(earlier) NOW (2026-11-29 19:40):** m10-unique-alert done (NPCScan dropped; ArpgUI alerts for Superuniques,
  goblins, classic rares + bottom-right queue), committed + pushed. **Next:** OWNER-CHECKS K-P. Open question to owner: make
  the "of Speed" affix work mounted / stack (today: run-speed aura, ignored mounted, max-not-stack).
- **(earlier) NOW (2026-11-29 16:20):** m10-quest-loot done: ALL OK 44 GM files, committed + pushed. **Next:**
  OWNER-CHECKS K/L/M/N. Note: after adding affixes, run `build-client-patch.py --server` (server ItemRandomSuffix.dbc) + restart.
- **(earlier) NOW (2026-11-29 13:45, owner playing Morda):** all committed + pushed (unitstate diagnostic, goblins in ArpgNPCScan,
  68 event fix, friendly Superuniques turn hostile, Brutusk teleport). **Next:** OWNER-CHECKS K/L/M. Auto-attack loss: on the
  next occurrence run `.arpg test unitstate Morda` BEFORE any relog, then `... fix`. Watch: 60-goblins once got 3 of 4 gear
  items (a gear roll found no base?) - passed on rerun.
- **(earlier) NOW (2026-11-29 01:10, owner playing Morda, allowed restarts):** m10-superunique-squares built (squares, trash +1..-4,
  aggro x0.6 / assist 6/18): ALL OK 01:45 (43 GM files, 110 unit), committed + pushed, live. **Next:** OWNER-CHECKS K/L results.
  Pushed before: 9b870eb1 (gathering catch-up, crafting, level-up glow removed). Open: add-on pack, `.arpg test unitstate`.
- **NOW (2026-11-28 21:35, owner away, asked to launch the client when green):** all of today is live and pushed (see Log).
  Open: add-on pack for friends, cutscene/auto-attack diagnostic command
  (`.arpg test unitstate`, proposed), OWNER-CHECKS C-H. Archive m9-*/m10-* after the owner's checks.
- **NOW (2026-11-28 17:15, owner playing Morda; server up with the 16:59 build):** today after m9: m10-companion-professions
  (Professions menu: all 14, trainers with all ranks/recipes via `ArpgHooks::TrainerSpells`, 996 rep/token recipes for gold),
  ArpgNPCScan + ArpgGatherData client addons, rare-exclusive loot floor 30%, health cap for Superuniques/Champions. Tests-only
  run 17:13 after test fixes (00/31/34/64). **Next:** if green commit + push; open: TomTom "outdated" (all tocs say 50400 -
  check TomTom\libs), add-on pack for friends (not started), OWNER-CHECKS C-F; archive m9-*/m10 after owner checks.
- **NOW (2026-11-28 13:10):** **m9-stacks-trainer** + **m9-champion-camps** done: **ALL OK 38 GM files 13:05**, 103 unit
  tests, committed + pushed; server up with both. Live: 999 stacks (hotfix rows), companion "Class trainer" (resets, Dual Spec,
  Proving Grounds, learn any profession), profession guard (client abandon refused + "[ARPG] <char> profession ..." log),
  Champion camps (100 yd / 4 monsters / 600 s; never quest/menu/scripted/friendly NPCs, `arpg_champion_exclude`), stand-in
  Superuniques (145 in 50 zones, 5 on the Wandering Isle), PerZone 3, ArpgUI camera ~2x. 51-dungeon-finder failed once
  (bots never queued; passed in the next two runs - flaky). Professions-lost bug: cause still **unknown**; watch Server.log
  for "[ARPG] Morda profession" lines. **Next:** OWNER-CHECKS C + D; then archive both changes and m9-charms/shrines/goblins/rifts.
- **NOW (2026-11-28 11:30, owner playing on account NORDON as Morda - no restart without asking):** change
  **m9-stacks-trainer** (owner while playing: 999 stacks, class trainer on the companion, ~2x camera zoom; bug "learned
  herbalism + jewelcrafting and my other professions were wiped"). Built: `Items/Stacks` (in-memory 999 + 9.8k Item-sparse
  hotfix rows, sql 2026_11_28_02 applied), companion "Class trainer" page (resets, Dual Spec, Proving Grounds, **learn a new
  profession** - the client's trainer refuses a 3rd because it has 2 profession slots), `Character/ProfessionGuard` (client
  abandon refused, "[ARPG] <char> profession learned/removed" log, `.professions abandon`), 2 upstream hooks (SetSkill,
  HandleUnlearnSkillOpcode), ArpgUI `Camera.lua` (installed), GM test 62. Professions bug cause **unknown**: no server path
  drops a profession on learning; Morda's saves only ever had Leatherworking (skill without spell 2108). **Next:** compile check
  done -> ask owner for the restart -> `rebuild-and-test.ps1` -> commit + push; OWNER-CHECKS C.
- **NOW (2026-11-28 04:15, overnight, owner asleep; check-ins :13/:43, wrap-up 09:07):** four new changes built in one go
  (owner: "spec out and start building while I'm asleep"): **m9-charms** (Charm Pouch 720000 granted at login, charms
  720001-3 + Unique charms 720010-12, lines count only inside the equipped pouch), **m9-shrines** (6 shrine buffs, kill roll
  1%), **m9-goblins** (Treasure Goblin 1000010: flees, escapes after 30 s, loot shower), **m9-rifts** (key per character,
  companion "Open a Rift", growth^level scaling, par time, final boss -> key +3/+2/+1/0, rewards; ArpgUI timer `Rift.lua`).
  Tests 58-61 + 7 unit tests (101). **ALL OK 35 GM files 05:04**, committed + pushed. Fixes on the way: pouch was a
  Warlock-only soul bag copy; charm values x3 (lines were +1-2 at level 60); finished rifts kept scaling a re-used instance
  (now erased); `AccountInstancesPerHour` 5 -> 60 in write-confs (every rift is a fresh instance). **Next:** owner checks
  OWNER-CHECKS B (tooltip lines on charms, feel of numbers, goblin pathing, rift par times); then archive the four.
- **NOW (2026-11-27 17:40, owner playing as account NORDON - no restarts/kicks without asking):** change **m8-friends**
  (mates play over Tailscale). Done without a restart: `backup-db.ps1` (auth + characters, before every rebuild; first backup
  17:23) + rebuild-and-test refuses to restart with real players online (`-Force`); sign-up page `arpg/signup/signup.py` +
  `start-signup.ps1` + `test-signup.ps1` (ALL OK, 12 checks incl. headless login); `write-confs -BindIP` / `network.local.ps1`,
  `set-realm-address.ps1`, `make-client-kit.ps1` (tested on a fake client); guide `docs/FRIENDS.md`.
- **Active (22:05): change `m6-start-quests`** (owner: Nordana, Night Elf Paladin, no quests after "Demonic Thieves"). New
  pairs borrow the Warrior's starting-zone class quests (`arpg_quest_proxy`, 105 rows, generator `gen_start_quests.py`), hook
  `QuestClassAllowed` in `Player::SatisfyQuestClass`, trainer steps complete on accept; GM test `57-start-quests` PASS; live
  since 22:08 and **verified on Nordana** (3116, 26945, 28723-28725 done). Full run 22:19: only 31-superuniques failed ->
  **found a Superunique bug** (pre-existing): a real player on another map (Nordana, Kalimdor) made every tick drop the
  Elwynn Superunique from tracking (lookup on the wrong map -> "gone", 300 s respawn, creature left untracked). Fixed in
  `Monsters/Superuniques.cpp` (`Live.mapId`, tick checks its own map only) + test 31 parks Arpgtesttwo in Jade Forest.
  Also (owner report 22:35): **main-hand unequip wiped affix lines** - upstream `Player::RemoveItem` cleared 2 PROP enchant
  slots ("held enchantments"); commented out (`// ARPG:`), + `Loot/AffixDisplayRepair` rewrites lines at login (Nordana's
  daggers 402254/403371 come back); test 22 checks lines_before = lines_after on a main-hand unequip.
  Built after the owner's "go": **ALL OK 31 GM files 22:48**, committed + pushed. Owner confirmed Nordana's dagger affixes are back after relog. **Next:** archive m6-start-quests + m6-any-weapon-skills after OWNER-CHECKS A.
- **Active (20:45): change `m6-any-weapon-skills`** (owner: no class ability needs a specific weapon or 1H/2H; shields stay).
  Done: `Core/WeaponReq` + 6 unit tests, `Character/AnyWeaponSkills` (35 class spells widened, Mutilate/Lava Lash/Wild Strike
  main hand), `.arpg test spellreq`, GM test `56-weapon-skills`, client patch builder (same 35/3). ALL OK 30 GM files 20:48,
  live on the server; committed + pushed; client patch installed 21:12. **Next:** owner check OWNER-CHECKS A; then archive. Hunter shots keep the ranged requirement (owner 2026-11-27).
- **Earlier (19:22):** m8 4.1-4.5 done and live: personal loot, highest-level scaling, `Arpg.Paragon.WorldTierMode`
  (highest; switch with `.arpg config set`), per-player shares, round robin for 2+ real players, `$FriendsBotCount`; tests 54 + 55
  with a second real test character (Arpgtesttwo, account ARPGTEST2, parked at `park-stormwind`). ALL OK 28 GM files. Committed +
  pushed. **Next:** owner's part of the friends setup (OWNER-CHECKS 5: Tailscale, firewall incl. MySQL 3307, local settings files),
  then one restart together; m8 4.6 = play with a mate.
- **Earlier today:** 13 of 16 changes archived; ALL OK 28 GM files / 87 unit tests at 17:12 (commits 4a60c143, a0ed215e).
- **Open changes (owner checks only):** `m2b-loot-pet-filter` (owner: companion Reforge/Transmog/Void windows, OWNER-CHECKS 3),
  `m6-blank-bases` (owner check OWNER-CHECKS 1), `m7-living-ah` (owner: auction house).
- **Blockers:** m13 Superunique mechanics: owner answered 1/4/5 (90% of current health, bots full / companion 50%, from level 1); ground markers + how to show 'not interruptible' to settle FIRST (options A/B/C in the m13 proposal), no code before; owner decisions for m8 4.x (OWNER-CHECKS 6); MySQL 3307 open to the network (owner: firewall rule). Owner checks in `docs/OWNER-CHECKS.md`. Client: always `Wow-64-all.exe`.
- **Bots:** on for play (500 since 2026-11-26; 300 before) via start-stack and rebuild-and-test (tests 51-54 need them). Bot rules: `openspec/specs/bots` after archiving m7.

## Roadmap (one change folder each; propose the backlog ones from the spec Doc when their turn comes)
| # | Change | Status |
| --- | --- | --- |
| 0-7 | m0, m1, m1b, m2-affix-loot, m2b-mount-shop, m3, m3b, m4, m5, m6-any-race-class, m6-any-weapon, m6-custom-items, m7-bots | archived 2026-11-27 |
| 2 | m2b-loot-pet-filter | done except owner check (companion windows) |
| 6 | m6-blank-bases | done except owner check |
| 7 | m7-living-ah | done except owner check (auction house) |
| 6 | m6-start-quests | done, ALL OK, verified on Nordana; archive with A |
| 6 | m6-any-weapon-skills | **active**: built, ALL OK, live, client patch installed; owner check A |
| 8 | m8-friends | **active**: sign-up, network, kit, backups done; multiplayer rules wait for owner |
| 9 | m9-charms, m9-shrines, m9-goblins, m9-rifts | **active**: built + GM tests; owner checks OWNER-CHECKS B |
| – | multiplayer with friends (client updater, Tailscale, group rules) | idea |
| – | loot pet gathers herbs/ore | idea |
| – | m15c-dk-flight-paths: level-1 DKs get every old-continent flight path at creation (core PlayerTaxi rule for level-55 DKs); strip to the normal faction nodes at first login; ask owner whether Moyrok keeps his | **active 2026-12-03** (owner: "build the flight paths thing") |
| – | m16-map-zone-levels: our zone level ranges on the world map (ArpgUI) | **active 2026-12-03**, owner check AO |

## Upstream sync
- Branch tracked: `playerbot` (beta: `playerbot-beta`, cherry-pick only) · Last sync: 2026-11-26 (26 commits, tag `pre-sync-20261126-1516`) · Cadence: every 2–4 weeks, or when a fix we need lands

## Environment facts (keep current)
| Item | Value |
| --- | --- |
| Repo | `D:\WoWMoPProject\LoA-Pandaria-Playerbots` |
| MySQL | 8.0.45, Server only, service `MySQL80`, port **3307**, StartType Manual |
| OpenSSL for the build | `C:/Program Files/OpenSSL-Win64-3.0` (3.0.22 full; libs in `lib/VC/x64/MD`); 4.0.0 in `OpenSSL-Win64` for other work — don't use. System32 has OpenSSL 3.5.2 DLLs (other app) → copy 3.0 DLLs next to server exes |
| Boost | 1.87.0 at `C:/local/boost_1_87_0` (= upstream CI; static libs; `BOOST_ROOT` only in `.vscode/settings.json`). 1.84 at `C:/local/boost_1_84_0` unused |
| Python | 3.14.10 via Python install manager (`py`) |
| DB GUI | DBeaver |
| Server DBs | `auth`, `characters`, `world`, `playerbots`; MySQL user `arpg` (password only in gitignored `arpg/scripts/mysql.local.cnf`) |
| Server data | `D:\WoWMoPProject\ServerData\` (db-dumps now; extracted dbc/maps/vmaps/mmaps later) |
| WoW client | `D:\WoWMoPProject\MOP-5.4.8.18414-enUS-Repack`, 5.4.8 build 18414 enUS. **Run `Wow-64-all.exe`** (unlocked: custom MPQs, from wowmodding.net file 367, audited) - fallback `Wow-64.exe` (from the owner's `D:\Downloads\Client-…-001.zip`; small private-server patch, classic login). `Wow-SF*.exe` = Stormforge builds, force Battle.net login → don't work. `Config.wtf`: only `SET realmlist "127.0.0.1"`, no portal (start-stack enforces it). Spare exes: `D:\WoWMoPProject\client-exes` |
| Toolchain | MSVC 14.44 (VS Build Tools 17.14), Windows SDK 10.0.22621 + 10.0.26100 |
| Machine | 24 logical CPUs, 32 GB RAM, fixed 26 GB pagefile. Build capped: `cmake --build build --config RelWithDebInfo -- /m:2 /p:CL_MPCount=6 /nodeReuse:false` (`--parallel` → out of memory, C3859/C1076) |
| Detached launches | Start long scripts with `Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = 'pwsh -NoProfile -ExecutionPolicy Bypass -WindowStyle Minimized -File "<script>"'; CurrentDirectory = '<repo>' }`. `Start-Process` from Claude's PowerShell tool can die with the tool's process tree (two rebuilds vanished mid-run on 2026-11-26) |
| Git remotes | origin = `git@github.com:Nordzon/LoA-Pandaria-Playerbots.git`, upstream = 1LineAtaTime (https) |
| SSH | Git uses Windows OpenSSH (`core.sshCommand`); github.com host key accepted |

## Log (newest first, one line each)
- 2026-12-03 20:10 q3-vehicle-quests: world restart + full run ALL OK 20:09; committed, pushed. m11e-workstations code written (not built).
- 2026-12-03 19:39 q3-vehicle-quests sweep 2: enterable-seat-without-click detector over all spawns; TCPP click port (19 entries), 24939 shore battery, 26708 siege tank, 4 ride quests via gen_quest_rides.py; applied, needs restart.
- 2026-12-03 18:50 q3-vehicle-quests: survey of unreferenced vehicle summon/ride spells; DB fixes for 26082, 26649, 26697 (applied, needs world restart); playbook section 7, field index fix (trigger = [23]).
- 2026-12-03 14:13 m11d-workbench-bracket-levels: gen_blank_bases.py adds level-scaled blanks below each slot/type's lowest real bracket (bracket item level, stats scaled; plate 40+), Workbench refuses higher-bracket blanks; full run ALL OK 14:12; committed, pushed.
- 2026-12-03 13:15 c2-swing-log: damaging spells (direct/periodic, not triggered) start the swing from any range, never damage-breakable CC or a CC'd target; no log/dump for spells. Full run ALL OK 13:13; committed, pushed.
- 2026-12-03 11:55 m10d-skin-no-fail: hook GatherCanFail, skinning never fails for real players (Arpg.Gather.NoFail); full run ALL OK 11:54 (48 GM files); committed, pushed.
- 2026-12-03 11:05 26058 Krom'gar guns playable (owner: "we're gaming"): click 78286, wave in mask 2 (gun shares it), Bombers faction 84 + Wing Commander credit SAI, Bombers fly Flying Machine loops (gen_krom_gar_bomber_paths.py), 23 s respawn, guns mask 3 (vanished after dismount; may need one more restart); Morda 26058 reset to 0.
- 2026-12-03 09:55 26058 Krom'gar heavy guns: no spellclick in DB (TCPP none either); SQL 2026_12_03_00 (click 78286, spell1 78295, quest condition) applied to DB, needs world restart. Quest chest Mechanized Air: bot-camped 5-min respawn (offered 10 s quest-chest respawn, owner to decide).
- 2026-12-03 07:50 m16-map-zone-levels: ArpgUI shows our zone ranges on the world map (hover "Westfall (10-18, up to 33)", continent labels, zone line); add-on only, installed; owner check AO.
- 2026-12-03 01:08 m15c-dk-flight-paths (hook ClassTaxiNodes: level-1 DKs no longer get every old-continent flight path; Moyrok reset to Alliance defaults) + c2-swing-log trigger/logging/swingreset; full run ALL OK, test-dk ALL OK; committed, pushed.
- 2026-12-02 23:02 c2-swing-log: ability-starts-attack workaround + flight recorder; m2e-lootpet-respawn (kill forgets the GUID in "done"); full run ALL OK; committed, pushed.
- 2026-12-02 21:50 "?" custom items: client hotfix cache lost records + old hotfix dates -> never refetched; fixed by re-stamping hotfix_data (restamp SQL, runs last). Wrong theories ruled out: logger, hotfix list size. restart-world: login server starts last.
- 2026-12-02 19:56 c2-swing-log: lost auto-attack on Moyrok (no error, Death Grip fixes per mob); swing logger written, rebuild + restart started (owner OK).
- 2026-12-02 19:20 m10-unique-alert task 8: queue box options (newest top/bottom, Size, Lines 1-20, drag to move); add-on only, installed; OWNER-CHECKS AM.
- 2026-12-02 13:55 owner: launcher teleport works (AL done). AJ (cutscenes/auto-attack) later on his Pandaren.
- 2026-12-02 13:50 m10-quest-arrow confirmed by owner ("simply great"): spec merged into quests, archived.
- 2026-12-02 13:42 q2-tcpp-import step 1: tcpp_ref.py (TCPP TDB 434.22011 -> SQLite, quest compare); 25839/25945: TCPP has no scripts, TC master none in C++/recent SQL. Full run ALL OK after 10-world-scaling rerun; committed, pushed.
- 2026-12-02 10:05 Ultrasafe Personnel Launcher (25839): per-spawn SAI gives credit on click, nothing launches; added to gen_quest_rides (action 15 + guid scripts); sweep: no other click/gossip event credit with a far hand-in.
- 2026-12-02 09:30 m10-quest-arrow: yellow arrow to the focused quest (separate from TomTom), minimap star, hide-in-combat, saved position; installed, awaiting OWNER-CHECKS AK.
- 2026-12-02 08:58 c1-cinematic-and-riders: full run ALL OK 08:57, committed, pushed, archived. Next: OWNER-CHECKS AJ/AI/AH.
- 2026-12-02 08:20 c1-cinematic-and-riders (code done, needs restart): Morda "out of range" next to Gnome Wing Commanders = 17 loose 42015 riders in mid-air (SQL deletes 42017 statics); square Superuniques only on ground spots (copied a floating rider); core: cinematic camera could stay as viewpoint (Begin over active, no timeout, stale pointer) - patched; unitstate shows on_cinematic/viewpoint, fix ends cinematic.
- 2026-12-02 07:30 worldserver crash 07:26 (Crashes/...[2-12_7-26-11]): playerbot NewRpgDoQuestAction::DoIncompleteQuest / LegacyPoiIndex after my live `.reload quest_template` - never reload quests with bots on. Backup 20261202-072844-manual, Morda 25945 status 3->1 (offline), restarted 07:30.
- 2026-12-02 07:25 q1-quest-travel-fixes: 25945 (Krom'gar Wagon ride quest) no longer an event quest - Morda could not hand it in after reaching the Fold on foot. SQL applied live + quest reload; OWNER-CHECKS AI.
- 2026-12-02 07:05 Owner client crash (Morda, monk) 07:00:14: Windows event 1000, Wow-64-all.exe, ntdll heap corruption 0xc0000374, no WoW crash txt. Server fine. Last server events: Superunique Pridewing Patriarch killed, loot beam on corpse, lootpet looted 5 items, unique alert removed. Owner: it happened walking up to the Stonetalon quest NPCs (Kilag Gorefang, area 4927; Morda = Horde Pandaren monk 28), "feels like a Monk thing". No phasing in Stonetalon, no monk-specific code of ours. `arpg/scripts/enable-crashdumps.ps1` (admin, once) -> minidumps in ServerData\crashdumps.
- 2026-12-02 00:10 Upstream sync: merged 20 commits from upstream/playerbot (tag pre-sync-20261201-223913); m2d-lootpet-scan; Rate.XP.* 1.0; ALL OK, pushed.
- 2026-12-01 17:45 m2d-lootpet-scan: corpse scan (pet/party kills), re-summon keeps target; rebuild-and-test started.
- 2026-12-01 17:05 m10c-gather-no-holiday: GatherMate2 data skips game-event spawns (Noblegarden eggs) and removes old imports.
- 2026-12-01 16:50 m2c loot companion walks back beside the player after looting; full run + 34 alone OK (owner restart agreed).
- 2026-12-01 15:55 m15b follow-up: Wandering Isle weapon racks are class phases (592 Warrior); condition now Warrior|DK, applied live + .reload conditions (owner Turak).
- 2026-12-01 15:35 m15b Pandaren DK Wandering Isle start (Warrior quests 30045/30038); ALL OK + test-dk OK.
- 2026-12-01 15:10 m14b: chain blues 5+ own quests (399 ends), DK blanks mail <40, early Frost Presence removed; ALL OK + test-dk OK; one core crash in test-dk (not reproduced).
- 2026-12-01 13:10 m15 DK from level 1 done (ALL OK + test-dk ALL OK), client patch installed, committed, pushed; TESTING.md 2b: extra scripts only when their paths change.
- 2026-12-01 12:10 m15 DK level 1 coded (owner approved plan); build next.
- 2026-12-01 11:15 m15 DK-from-level-1 plan drafted (start zones, class-step skip, spell levels 1-87, talents, gear) for owner approval.
- 2026-12-01 11:10 m11c + m10b committed, pushed, archived (59 flake: wait after shrine use).
- 2026-12-01 10:45 run 10:21: 68 + 71 PASS (m10b + m11c), 73 FAIL (interrupt kicked a neighbouring leftover Superunique); fix: `.arpg superunique interrupt` targets the one running a mechanic (MechanicSuperunique). Rerun started.
- 2026-12-01 10:20 OWNER-CHECKS tidied (25 confirmed); m10b-gather-next-tier coded (70 rows ore/leather/herb, 1-4 next tier from its level), Borean Leather id fix in skinning catch-up.
- 2026-12-01 09:55 m11c-workbench-brackets coded (any bracket, recipe-colour skill-ups, blue 3 / epic 5 catalysts, essence 0/5/15 per 10 levels); waiting for the owner to allow a restart.
- 2026-12-01 owner confirmed m14 interpretations (81+ zones: only the main chain epic; "80+" zone = range starts at 81).
- 2026-12-01 08:53 ALL OK (m14 + 73 fix), committed, pushed, m14 archived.
- 2026-12-01 08:34 full run: 74 PASS, 73 FAIL (forced mechanic refused while the Superunique was mid pool-skill cast - a leftover square Superunique started the fight); fix: ForceMechanic interrupts the current cast first; rerun started.
- 2026-12-01 08:15 m14-quest-chain-rewards built (generator: same-zone chains of 3+, 1,211 ends / 25 epic capstones; reward blank at min(level, zone max)); full run started.
- 2026-12-01 00:15 Shrines a quarter of their size (owner: big ones snapped the camera in): gameobject_template 800201-800206 size 1.4 -> 0.35 (SQL 2026_11_28_01), new Arpg.Shrine.Scale override for live tries; test 59 OK.
- 2026-11-30 23:55 m13 owner follow-ups: markers vanish at once on interrupt (250 ms checks, per-mechanic generation), random interruptible/solid, cast time 5.0 s at 10 -0.2 s per 10 levels (Core MechanicCastMs + unit test, base per shape arpg_mechanic_shape.cast_ms), cadence first 4-8 s / then 10-15 s; test 73 OK, 132 unit tests.
- 2026-11-30 23:30 m13 done: 2 ground mechanics + 2 pool skills (+ stun from 60) per Superunique, ArpgUI countdown; bugs found by test 73 (movement-interrupted carrier, 95% zone hole in square/triangle, dangling settings ref) fixed; committed, archived.
- 2026-11-30 22:55 m13 implemented (rules, runtime, cast-time hook, skill pool + stuns, ArpgUI countdown, GM test 73); full run next.
- 2026-11-30 22:30 m13 spike reviewed live with the owner: Earthquake area triggers (scaled), 11 shapes from circles, explosion mix 60081/46419 (76841 crashes the client), nova with centre circle; design approved, implementing.
- 2026-11-30 19:02 m11b + m12 green (full run: 30 needed q=3 not q=2 + a rerun after the headless hold expired; 10/55 earlier flake/ordering), committed, pushed, archived. m13 draft + questions written.
- 2026-11-30 18:40 m12-drop-tables written (Core/DropTable + 4 unit tests, DropTableItem for Champions + Superuniques, no bad-luck counter, 5 GM tests updated); waits for the m11b run to finish.
- 2026-11-30 18:20 m11-crafting done: Workbench + Imbue + no auto catalysts + supplies, full run green (66 regex: 10+ attackers; rerun alone OK), commits 504a7280 + 313071b7 pushed, archived. Started m11b-exchange-costs (x3 essence prices).
- 2026-11-30 17:57 m11: trainer fix + supplies + Workbench ALL OK 17:49 (45 files). Imbue server + window + GM test 72 written (compiles); full run started 17:55.
- 2026-11-30 16:57 Owner: companion trainer fixed (list sent with the menu open). Supplies: gen_supply_shop.py (recipe reagents base-game vendors sell for gold: 211 items, 11 professions; hidden vendors 1,000,300+; SQL 2026_11_30_01), companion profession menu "Supplies". Rebuild after the running test run.
- 2026-11-30 16:46 Companion trainer still silent (Undercity trainer fine, no Lua errors): the companion closed its gossip BEFORE sending the trainer list; now sent with the menu open (closed only on failure). Rebuild started.
- 2026-11-30 15:29 Companion trainer "opens nothing": server sent Nordica all 143 Alchemy spells -> client-side; companion gets the PROFESSION trainer NPC flag 0x40 (real profession trainers have it). Rebuild started; owner to retest.
- 2026-11-30 15:25 Full run 43/44: 32-potions failed because the rebuild re-applies every SQL file and 2026_11_22_10 still inserted 6-column potion drop rows -> error -> every later SQL file skipped (state survived: all idempotent and applied before). 22_10 no longer touches arpg_potion_drop; all SQL re-applied; 32 passes alone. Lesson: a schema change must keep older SQL files valid.
- 2026-11-30 14:56 Potions v2 (Health/Mana 25%, Rejuv 20%, one item per kind drops; Regeneration = Restorative Potion 9030, out of combat, 100% over 15 s, no shared cd; SQL 2026_11_30_00), account-wide professions (Character/AccountProfessions, login sync from the account's other characters), pet loots in combat (WaitForCombatEnd 0), companion trainer: diagnostic "N of M spells fit" (cause of "opens nothing" not found yet). Rebuild started.
- 2026-11-30 09:03 Untargetable "Unique Ash'ari Crystal": pool had 5 unfightable creatures (Ash'ari Crystal, Reth'hedron's Target, Plague Sprayer, Nightmare Figment, Vern - not selectable / trigger / no type / immune to PC); LoadSuperuniqueData skips them, gen_superuniques.py filters them. Rebuild started.
- 2026-11-30 07:40 Loot filter presets (8 rules, "off ..." = listed not applied; checkbox per rule, "Add presets", new characters get them), upgrade check only when an enabled rule uses vs=; full run 42/44 (33: test expected the list format - fixed, passes alone; 68: event output capped at 30 lines, raised to 120 - takes effect at the next build).
- 2026-11-30 07:12 Paladin shield kept coming off: the loot filter's upgrade check called Player::FindEquipSlot, which unequips the off-hand when asked about ranged weapons / staves; own InventoryType->slot table now (no side effects), `.arpg filter upgradecheck`, GM test 33. Rebuild started.
- 2026-11-29 23:35 TomTom arrow 1600 yd off for a square Superunique across a zone border (coords on the monster's zone map, arrow on the player's): ARPGU now ends with the zone; ArpgUI MapAreas.lua (generated from WorldMapArea.dbc, 265 zones) picks the map. Needs client restart (new toc file). Rebuild started.
- 2026-11-29 23:15 Full run 43/44 (69: event log flooded by scaling lines -> event check dropped), 69 alone OK. Owner saw no Champions during the run: smoke pins Camps 0 server-wide.
- 2026-11-29 23:00 No soulbound: Items/Binding (Arpg.Items.NoBinding: template Bonding 1-3 -> 0 except account-bound, frees bound items at login), client patch Item-sparse.db2 (54935 items). Patch install needs the client closed. Rebuild started.
- 2026-11-29 22:35 Blank bases require their bracket's FIRST level (bracket 10 -> 1, 20 -> 11 ...; was the top) so levels 1-9 get spec gear, not just cloaks; hotfix date 2026-11-29 22:30. "Saving the Young" (24623) = Lorida's bags full (start item needs a slot). Restart started.
- 2026-11-29 22:05 Owner: queue removal of dead monsters fixed (rows grey out in combat, removed after). Event recording switched back off.
- 2026-11-29 22:00 UniqueAlert: TomTom arrow per monster id, removed on ARPGX (dead/gone/out of range) and on x-dismiss; installed in the client (/reload).
- 2026-11-29 21:00 Move speed affixes (of Speed, Long Road, Paragon) via new core hook ArpgHooks::SpeedMultiplier in Unit::UpdateSpeed (run/swim/flight, mounted too, stacking) instead of the run-speed aura 13889. Rebuild started.
- 2026-11-29 20:35 Unique alert v3: server follows announced monsters (UpdateAlerts: dead/gone/beyond leave 350 -> ARPGX, re-announced when back within 100), per-character distances from ArpgUI sliders (`.alertrange set`), x-dismiss until logout. Rebuild started.
- 2026-11-29 20:10 Unique alert v2: Champions as their own kind (rare scan saw their Rare-portrait copies), creature id in ARPGU, ArpgUI options panel (Queue/Alert per kind, Champions queue-only), queue rolling 10 no expiry + x dismiss/ignore. Rebuild started.
- 2026-11-29 19:50 UniqueAlert TomTom arrow 2400 yd off: TomTom v50400 AddWaypoint is (x, y, desc) - now AddMFWaypoint(map, floor, x, y). Scan radius stays 100 yd (server check was right). Add-on copied to the client.
- 2026-11-29 19:40 m10-unique-alert final: classic rares (ScanRaresNear, 2 s), bottom-right queue, _NPCScan + ArpgNPCScan moved to Interface/AddOns_disabled (ArpgNPCScan + gen_npcscan.py removed from repo). Full run 43/44 + 31 alone OK. Windows macro `near` and sDBCManager is an object (use `.`).
- 2026-11-29 17:30 m10-unique-alert: _NPCScan sees each monster once (creature-cache trick); server now sends ARPGU lines (Superunique within 100 yd, goblin spawn) -> ArpgUI UniqueAlert.lua (banner, sound, coords, TomTom, target button). Rebuild started.
- 2026-11-29 16:55 m10-quest-rides: gen_quest_rides.py sweep (70 click/gossip-credit quests, 19 ride-like); 6 credit-only rides get a teleport to the hand-in (SQL 2026_11_29_01, live); flight quests already had taxi links.
- 2026-11-29 16:20 ALL OK 44 GM files. Fixes on the way: quest swap deferred to the next player update (hook freed the item -> crash 15:17), above-level items always swapped down, blank fallback by loot level + class armour type, server ItemRandomSuffix.dbc regenerated (affixes 77+ had no name rows). Overlapping test runs (rebuild while a run tested) wipe test overrides - wait for a run to end.
- 2026-11-29 14:30 m10-quest-loot: quest rewards -> blank at player level, 464 new blanks (down-scaled blue/epic + Str mail, ids appended), spec-pass blank fallback, 10% share wearable; GM test 70. SQL applied, rebuild started.
- 2026-11-29 13:45 Full run 41/43 (30-champions nuke timing, 60-goblins 3/4 gear) - both PASS on rerun (7 files ALL OK 13:42); committed + pushed.
- 2026-11-29 13:20 Superuniques friendly to the player turn hostile (faction 14; Apothecary Falthis Forsaken vs Horde Morda); Brutusk click teleports to Gorka (SQL 2026_11_29_00, quest 13628 had no ride script); Brewmaster x85% = Blizzard "Hotfix Passive" 137023 (owner: keep). Rebuild started.
- 2026-11-29 13:10 `.arpg test unitstate <char> [fix]` live (13:03 build). Run: 54-bots (Spy fought by another bot, flaky) + 68-gathering (event only recorded with the throttled notice - fixed in source, needs a rebuild) failed; NOT committed yet. Owner could not reproduce the auto-attack loss with spec swaps; affix auras 44605/13889/87330 checked (speed/haste/pushback only), Superunique/Champion spells only slow/damage. Treasure Goblins added to ArpgNPCScan (installed).
- 2026-11-29 12:40 Owner lost auto-attack again after weapon swaps (Monk Morda): weapon skills intact (15/15, dual wield) - not the off-class weapon. Added `.arpg test unitstate <char>` (read-only, not built yet; deploy with the next restart) + check in 16-any-weapon.
- 2026-11-29 01:46 ALL OK 43 GM files; test 10 made self-contained (level pins) + Spy probes retry 75 s (bots kill it); m10-superunique-squares committed + pushed.
- 2026-11-29 01:10 m10-superunique-squares: one Superunique per 400-yd square (Arpg.Superunique.Square*), trash +1..-4 (LevelBelowMin -1), aggro x0.6 + assist radii 6/18 (write-confs); GM test 69, 110 unit tests; full run started.
- 2026-11-29 00:40 Full run ALL OK (42 GM files, 109 unit); catch-up tie fix (Ghost Iron shares Copper lock 38 -> older entry wins); committed 9b870eb1 + pushed.
- 2026-11-29 00:20 Level-up glow/sound: Arpg.Scale.Radius 100->150 (beyond the 90-yd view), TickMs 1000->500; client patch hides SPELLS\LevelUp\LevelUp.M2 (Invisible.M2) and mutes SoundEntries 124/888 (Arpg.Client.MuteLevelUp). OWNER-CHECKS K.
- 2026-11-29 00:00 — Owner: "requires skinning 110" is the CLIENT's own check (creature level) -> skinnable corpses drop to the level the killer's Skinning allows 0.5 s after the kill (real level kept for the leather bracket); gathering XP 3 -> 1.5 (write-confs).
- 2026-11-28 23:45 — Gathering catch-up (owner: "thorium with 1 skill grants copper"): above-skill herb/ore loot refilled from the best node the skill allows (Core::PickFallbackNode, node table from Lock.dbc + spawns), skinning leather by bracket (also unblocks skinning scaled mobs), fishing pools no catch; core: skinning check hook. Unit 108.
- 2026-11-28 23:50 — Crafting: 5 points per skill-up (write-confs CraftSkillGain), recipes yellow +25 / grey +50 (hook in Player::UpdateCraftSkill). Bundled with the gathering change; needs restart + client patch (client closed).
- 2026-11-28 23:40 — Less profession grind: gather at any skill (failed = skill-up only; core hook in Spell::CanOpenLock + EffectOpenLock; client Lock.dbc requirement 0 for herb/ore/fishing), trade goods x2-4 per stack; GM test 68. Needs restart + client patch reinstall (client closed).
- 2026-11-28 23:00 — Loot filter: `gear=` condition (Core + unit test filter_gear_only, 107), quick buttons sell grey/white gear only (owner: White: Sell sold copper/stones), ArpgUI LootFilterBuilder.lua ("New rule..." window, /lootrule).
- 2026-11-28 22:40 — Gathering nodes respawn in 30 s (66,258 herb/ore/fishing spawns, arpg_node_respawn, stock kept; 2 script-only negative timers left alone). Full run: only 30-champions nuke timing failed, passed alone 22:40 (flaky: watch).
- 2026-11-28 21:35 — Owner: TomTom shows no "out of date" warning (item closed).
- 2026-11-28 21:30 — ALL OK 41 GM files, 106 unit tests: m10-caster-power + m10-spec-drops + free respec + auction affix lines + minor professions; test fixes: heal test revives, combat-bot test revives a dead bot (54 had failed twice), orphaned `tail` watchers locked rebuild.log (killed; TaskStop does not end them). Committed + pushed.
- 2026-11-28 20:30 — m10-spec-drops: spec-weighted drops 65/25/10 (main-stat index in Substitution), heal proc cooldowns 500/1000 ms; heal procs fall back to the nearest attacker / enemy in 30 yd; GM test 67, unit 106.
- 2026-11-28 20:00 — m10-caster-power: 11 Intellect-only affixes (spell leech, Steady pushback+pack, heal shield, heal procs single/nova), Vampiric physical-only, item_stat column, client patch rebuilt; secondary professions learnable (first rank needs no skill); GM test 66 + .arpg test heal.
- 2026-11-28 19:30 — Auction affix lines: ArpgUI AuctionTooltip.lua + player `.ahinfo data` (auction list packet has no PROP enchant slots); free companion respec (`Arpg.Companion.FreeRespec`, Dual Spec cost 0). Test 53 + `.arpg test ahpreview`. Owner idea queued: ways for healers/casters to handle packs (design round).
- 2026-11-28 18:10 — Trash 2-4 levels below the player (Arpg.Scale.LevelBelowMin/Max, minions too); `.arpg config reset` + rebuild-and-test clears test overrides after a run (camps had stayed off live). Test 65, unit test trash_level_below (104).
- 2026-11-28 17:40 — Owner: auto-attack (also /startattack) stopped after the live Scale.Enabled 0/1 toggle + .arpg reload at 17:24 while fighting a scaled Darkened Horror; /reload did not help, relog fixed it. Watch: avoid toggling scaling with the owner in combat; if it recurs, check HandleAttackSwingOpcode refusals.
- 2026-11-28 — arpg_health_fix (Darkened Horror Health_mod 272 -> 1, live via .reload creature_template; stock kept). Tests-only run ALL OK 39 GM files 17:24.
- 2026-11-28 — Companion Professions lists all 14 (learn Apprentice inside); health cap for Superuniques/Champions (Darkened Horror x272 -> 232k hp Unique on the Wandering Isle), stand-ins skip Health_mod > 3 (137 left). Tests 00/31/34/64 hardened (companion off at run start).
- 2026-11-28 — m10-companion-professions: companion Professions -> per-profession trainer (all ranks/recipes, hook ArpgHooks::TrainerSpells) + 996 rep/token recipes for gold (13 vendor pages, arpg_recipe_price): ALL OK 39 GM files 16:27, pushed.
- 2026-11-28 — ArpgGatherData addon: 45,475 nodes from our world DB (herbs 23,084, ore 17,622, fishing 2,848, treasure 1,921) injected into GatherMate2 1.27-2 (last 5.4.8 build; Data v23.2 is the matching official DB). Not yet tried in the client.
- 2026-11-28 — m9-rare-loot-floor: 164 rare-exclusive drops (mounts/toys/pets) of pooled rares floored at 30% (stock kept in arpg_rare_loot_floor), live via .reload; 31-superuniques PASS.
- 2026-11-28 — ArpgNPCScan helper addon (600 Superuniques watched, 456 replaced rares ignored in _NPCScan); owner add-on list doc (minimap/quests/coords). Superunique copies keep the rare's loot + achievement credit (KillCredit).
- 2026-11-28 — m9-stacks-trainer (999 stacks, companion class trainer, profession guard, camera) + m9-champion-camps (camps, stand-in Superuniques everywhere, PerZone 3): ALL OK 38 GM files, pushed. SPEC 4.3/4.7/4.8 updated.
- 2026-11-28 — m9-charms/shrines/goblins/rifts specced + built overnight; ALL OK 35 GM files / 101 unit tests 05:04 (fixed: Describe link clash, Warlock-only pouch, charm values, lingering rift scaling, instances/hour 60).
- 2026-11-27 — Owner: Nordana's dagger affix lines back after relog (login repair works).
- 2026-11-27 — Fixed: Superuniques dropped from tracking when a real player was on another map; main-hand unequip wiped affix lines (upstream clearing disabled + login repair). ALL OK 31 files.
- 2026-11-27 — m6-start-quests: new race/class pairs borrow the Warrior's starting-zone class quests (Nordana stuck in Shadowglen); upstream hook in SatisfyQuestClass.
- 2026-11-27 — Owner: Hunter shots keep needing a bow/gun/crossbow (m6-any-weapon-skills, as built).
- 2026-11-27 — m6-any-weapon-skills: class abilities take any melee weapon in any hand (server SpellInfo + client patch); shield/ranged kept; SPEC 4.9 updated.
- 2026-11-27 19:22 m8 multiplayer rules live: ALL OK 28 GM files (new 55-friends, fixes in 30/54; probes `scaled`/`tiered`; test spot park-stormwind). Committed + pushed.
- 2026-11-27 18:45 m8 multiplayer rules coded (personal loot, highest-level scaling, WorldTierMode, per-player extras, round robin, friends bot count), test 55 + Arpgtesttwo; compiled + unit tests OK; waiting for the owner to log out for the restart run.
- 2026-11-27 17:40 m8-friends started (owner: mates sign up + play): backups before rebuilds + no-restart-with-players guard, sign-up page (test-signup ALL OK), bind/realm scripts, client kit, docs/FRIENDS.md. Found: MySQL 3307 listens on all interfaces with an allow-any firewall rule (owner to restrict). No restart done (owner playing).
- 2026-11-27 17:12 cleanup round: 13 of 16 changes archived (specs merged; deltas written for m4/m5/m6-race-class/m7); playtests -> OWNER-CHECKS. New test tools `test sell|relog|bot`, `scale combat bot`; tests 21/22 extended, new 54-bots. Owner: bots never Need (pinned LootNeedRollLevel 1), shared Superunique Unique counter (`SharedBadLuck`). ALL OK 28 files, 87 unit tests.
- 2026-11-27 08:15 corpse loot preview (m2 4.11) + m6-blank-bases (1,495 blanks; drops 10%, crafted, companion shop; max affixes; craft hook in Spell::DoCreateItem). Full run ALL OK (27 files), 87 unit tests. Owner checks next.
- 2026-11-27 07:40 owner morning checks: beam/glow/mount vendor/potion text/starter gear ok. "Plain blues" = stock Wow-64.exe (use Wow-64-all.exe). Potion "Use:" text moved from the patch Spell.dbc to ArpgUI Potions.lua (generated PotionData.lua); `--spell` keeps the old way. Open: blank-bases answer, Unique pity per Superunique (ask owner).
- 2026-11-27 02:43 all work without owner input done; server healthy (500 bots); check-in cron stopped. Next: owner's OWNER-CHECKS round + blank-bases answer; recreate the check-in job when work runs again.
- 2026-11-27 02:10 m7 3b.3: party bots score corpse loot by its plan (PlannedStatLines: plan affixes at mid range, read-only); `.arpg test planscore`; test 52. Full run ALL OK (26 files).
- 2026-11-27 01:40 overnight queue done and pushed: world Superuniques (461/83 zones), Champions 5%, glow + loot beam (test 30), potion tooltips (client patch installed). OWNER-CHECKS rewritten for the morning. Waiting: blank-bases answer.
- 2026-11-27 01:35 overnight: Superuniques in all open-world zones (gen_superuniques.py: 461 in 83 zones, Unique copies regenerated), Champion chance 5%; visuals: Champion + Superunique glow 117230 (Arpg.*.VisualAura), loot beam 120720 on corpses with green+ items (Loot/LootBeam, invisible marker); potion tooltips via the client patch (Spell.dbc descriptions of the 15 potion spells; built + installed, live at the next client start). Build of all of it running.
- 2026-11-27 00:52 owner check 3 fixes building: suffix factor on planned loot (loot window names), mount vendor window (`2026_11_27_01_arpg_mount_vendor.sql`, applied), loot-filter empty-marker, low-level floor fallback, starter gear. Potion tooltip needs a client patch (open).
- 2026-11-27 00:55 owner: corpses not lootable without the companion = mob tagging (a Superunique killed by .arpg command without a hit is not the player's); companion loots through the server, so it worked. Owner: not worth chasing (test commands only). Found on the way: deleting every loot-filter rule re-armed the default sell rule after a restart - fixed (empty marker row; Lokond marked), unbuilt.
- 2026-11-27 00:35 owner: Superuniques drop only catalysts at level 4 - the blue floor/Unique base find no blue that low (and the loot table substitutes down to greys, which the default filter sells). FloorItem now falls back to a green at the level, then a blue up to +10 levels; test 30 low-level check. Unbuilt (owner playing).
- 2026-11-27 00:25 m6 starter gear: gen_any_race_class.py adds the reference race's CharStartOutfit items as playercreateinfo_item for all 43 new pairs; SQL applied to the DB (owner playing: live at the next restart, then creation test + commit).
- 2026-11-26 23:50 owner check 2: companion + Superunique invisible, no Champion tags = MoP creature GUID holds 20 bits of the entry; our entries 5M/6M/7,000,001 were cut. Renumbered: Champion copies +400,000, Unique +700,000, companion 1,000,001 (gen_monster_tags, config, LootPet, SQL applied; `2026_11_27_00_arpg_entry_fix.sql` drops 7000001 + potion description text); range checks 300,000 wide; `.arpg test entries` + smoke check. Professions panel OK; AH skipped by owner. Unbuilt until the owner allows a restart.
- 2026-11-26 23:30 m7 bot crowding (dynamic level brackets, config only; 215/500 bots moved to the player's bracket); `.arpg champion clear` + test 10 keeps its probe plain (it had rolled Champion); test 51 queues at 90 (where crowding puts the bots); `.arpg progress` + run-gmtests prints per-file progress in the worldserver console. Full run ALL OK (26 files); owner client opened 23:29.
- 2026-11-26 22:55 rebuild runs died silently twice (19:41, 22:24) right after the stop step: Start-Process from Claude's PowerShell tool shares its process tree. Relaunched via CIM Win32_Process.Create (survived); method in Environment facts.
- 2026-11-26 22:35 owner checks read: visuals picked (120720 beam, 117230 glow), any weapon OK, catalyst OK, creation findings (starter gear, monk start, sleeping) queued; OWNER-CHECKS rewritten (done sections removed, handy commands table, auction house added). Bot crowding = upstream dynamic level brackets (write-confs, weight 10, factions synced) - run in progress.
- 2026-11-26 22:05 full run ALL OK (26 files); creation tests: Undead Monk + Pandaren Warlock OK (Pandaren DK refused by the stock level-55 rule, not a bug). rebuild-and-test now reinstalls the client addon when the client is closed. Committed: race/class fix, ArpgUI fix, living AH.
- 2026-11-26 21:55 owner quality gate (in game): BUG m6-any-race-class - generator ORed new races into race-specific intro spells (playercreateinfo_cast_spell): new Pandaren got Undead 'Rigor Mortis' (rooted on the ground). Fixed: table restored from the 11-21 dump (`2026_11_26_02_arpg_fix_cast_spell.sql`, applied to the DB, live after a restart), generator skips it and reads `CharBaseInfo.dbc.blizzard`. ArpgUI Loot.lua: label:SetScript error stopped the file (no L button) - fixed; client had an old addon copy -> hot-installed (Professions appended to the installed Loot.lua; run install-addons.ps1 at the next client restart). OWNER-CHECKS: handy commands (level, tele, unaura). Uncommitted until the next green run.
- 2026-11-26 21:10 m7-living-ah written, NOT built (owner playing since 20:47): write-confs AHBot seller on (materials-weighted), hook `ArpgHooks::AuctionBotItem` in AuctionHouseBotSeller.cpp (// ARPG:), `Loot/AuctionRolls` + playerless `RollForAuction` (ApplyRoll -> ApplyRollAt, player nullable), `.arpg test ah`, test 53. NEXT: when the client is closed, full rebuild-and-test, fix, commit.
- 2026-11-26 20:50 m7 party bot gear: GroupScript OnAddMember rolls a party bot's equipped greens-epics once at tier -1 (`AllowNextBotRoll`); test 52 picks a bot with rollable gear, checks gain >= 0; test 31 revives before the kill (flaky death). Quality gate: full run ALL OK (25 files), owner client started 20:47. Owner playing: no restarts until he says.
- 2026-11-26 19:05 m7 bots understand affixes v1: playerbots `StatsWeightCalculator::ExtraItemStats` hook (5 lines, // ARPG:) + mod_arpg `Bots/BotItemScore`; `.arpg test botscore`; test 52. Test infra: hold 1200 s (run now > 10 min), `*<secs> regex`, test 51 polls the proposal. Full run 24/25 + test 51 rerun OK.
- 2026-11-26 17:40 m7: 500 bots (mean 44 ms / median 13 / p95 119, 4.8 GB); Dungeon Finder any level via upstream LFG.AnyLevel + AiPlayerbot.LfgAnyLevel (window 3) in write-confs, no code; test 51 (level 50 queues Deadmines, bots fill -> proposal). Full run 23/24 + test 51 rerun OK. NEXT: affix-aware party bots (one playerbots hook).
- 2026-11-26 17:10 m2b-mount-shop: companion "Mounts for gold" (64 reputation mounts, 5000 g, pages + price popup); test 35; full run ALL OK (23 files). NEXT: m7 bots (500, Dungeon Finder first).
- 2026-11-26 16:40 m6-custom-items 3.2/3.3: companion Salvage (preview + confirm, essences by affix) and Buy catalysts (10/30/90); `.arpg test salvage`; test 29; full run ALL OK (22 files, 83 unit). Only owner check 4.1 left. NEXT: companion mount shop.
- 2026-11-26 16:12 m6-custom-items 2.1/2.2: catalyst drops (Champion leader 25%, Superunique 100%, band by level tier) + next craft uses up the lowest fitting catalyst; tests 28/30. Test 40 race fixed (events cleared before the Paragon change). Full run 21/22 + test 40 rerun OK. NEXT: salvage + buy catalysts in the companion dialogue (3.2/3.3).
- 2026-11-26 15:55 m6-custom-items: items 700001-700003 (Lesser/Greater/Grand Catalyst), 700010 (Salvaged Essence) via item_template + hotfix_data; `.arpg test count`; `Core/Salvage` + 4 unit tests (83); test 29; full run ALL OK (22 files). NEXT: catalyst drops + auto-use in crafts (2.1/2.2).
- 2026-11-26 15:40 `.arpg test visual <char> <spellId>|clear` (owner picks loot beam + Champion glow; 17 candidates all apply, listed in `docs/OWNER-CHECKS.md`); test 05; full run ALL OK.
- 2026-11-26 15:30 first upstream sync: 26 upstream commits (22 world-DB quest/event fixes + 4 core crash guards), no overlap with `// ARPG:`; backup + tag `pre-sync-20261126-1516`; full run ALL OK (21 files). Script fixes: fetch tags with --force (upstream moved `ci-playerbot`), stop servers before building (exes were locked).
- 2026-11-26 15:20 m6-any-weapon done: 15 proficiencies at login/level-up for real players (Bots/DualWield knobs off), test 16; full run ALL OK (21 files). `docs/OWNER-CHECKS.md` written (visual candidates, spawn commands).
- 2026-11-26 owner answered every open question (see "Owner decisions 2026-11-26"); queue set. m6-any-weapon built (change folder, `Character/AnyWeapon`, test 16).
- 2026-11-23 11:15 backlog without the owner is empty (rest = owner checks/answers, upstream sync, m7); servers healthy (300 bots); check-in cron stopped. Next session: owner answers from Blockers, then recreate the check-in job if work runs.
- 2026-11-23 10:45 upstream dry run: 11 new commits on upstream/playerbot, all world-DB quest/event fixes (`sql/updates/world/2026_11_22_00..10`), no code, no overlap with `// ARPG:` patches - low risk; real sync (m0 4.5) left for the owner to start.
- 2026-11-23 10:25 m0 5.1: CODEMAP guessed paths verified (no **?** left); ticked m2 5.1 (sell formula unit test existed), m2b 3b.5/3b.6 (covered by `.arpg lootpet` + test 34). Docs only.
- 2026-11-23 10:10 m1-world-scaling 3.4: bot lock GM test (`.arpg scale combat <char> <spawnId> on|off|status`: a Young Wolf stand-in on a player faction; neutral mobs (faction 7) need faction 14 for the fight) - test 10 passes.
- 2026-11-23 09:05 m1b-all-professions 2.1: ArpgUI professions panel (all 11 listed from the server line `ARPGT|`, secure buttons open each window); full run ALL OK.
- 2026-11-23 08:35 m6-any-race-class: CharBaseInfo client rows + server copy, headless Undead Monk creation test OK; gmtest `*` retry directive (test 40 world-tier check waited a fixed 4 s and once saw no event).
- 2026-11-23 07:10 — m6 any race x class: change folder + generator; server has all 165 race/class pairs (start, actions, items, level stats, class masks).
- 2026-11-23 06:55 — m7 bot affix scoring analysed (needs ~8 playerbots touches, parked); next: m6 any race x class.
- 2026-11-23 06:45 — Docs catch-up: TESTING coverage table (potions, crafting, loot filter/pet, companion, Superuniques, Paragon, dungeons, raids), SPEC 4.7 implementation notes.
- 2026-11-23 06:32 — m2 4.3 complete: CC/snare reduction (aura duration), cooldown rate (shortened after the cast), skill-up (polled), pet range (companion reach), Socketed (prismatic socket enchant 3729); all 35 effects roll; `.arpg test debuff`. **All 20 GM files pass.**
- 2026-11-23 05:30 — ArpgUI: loot companion button (L) and loot filter panel over new player commands `.lootpet`, `.lootfilter`; `.arpg filter data`. **All 20 GM files pass.**
- 2026-11-23 05:00 — m2b companion looks (9 models, gossip "Change appearance", saved per character, `.arpg lootpet model`) + shop (`npc_vendor` water/bread/flour/spices/parchment/vellum). **All 20 GM files pass.**
- 2026-11-23 04:39 — m2b full bags: the companion rolls and mails what does not fit ("Loot Companion", 12 per mail); test tools `fillbags`, `champion kill … all`. **All 20 GM files pass.**
- 2026-11-23 04:01 — m2b companion roles: NPC flags from `Arpg.Companion.*` (cleared in combat), gossip menu opening the native vendor/repair, bank and mailbox windows. **All 20 GM files pass.**
- 2026-11-23 03:49 — m2b loot pet v1: `Loot/LootPet` (follow, kill queue, corpse walk + reach timeout, transfer via the core store path, re-summon, persists), `.arpg lootpet`, test 34; test pack `kill loot`. **All 20 GM files pass.**
- 2026-11-23 03:00 — m2b loot filter: `Loot/LootFilter` (+ Core), `character_arpg_lootfilter`, `.arpg filter list|add|remove|move|reset`, applied when loot is planned; test 33. **All 19 GM files pass**, 79 unit tests.
- 2026-11-23 02:05 — m2b started: `Core/LootFilter` (ordered rules, protected items, text form; 79 unit tests).
- 2026-11-23 01:57 — m5 raids: solo raid entry (`Instance.IgnoreRaid = 1`), test 50 enters Molten Core (raid table x tier 1). **All 18 GM files pass.**
- 2026-11-23 01:30 — m5 Ascended affix tiers T6-T8 in raids (raid tier + Paragon gate, values 110/120/130% of T5, `.arpg test give … raid <tier>`). **All 18 GM files pass**, 74 unit tests.
- 2026-11-23 01:06 — m5 dungeon scaling: AutoBalance on, `// ARPG:` hooks (InstanceScale, InstanceLevel), party table/raid tiers/solo roles, level selector, test 50 (solo Deadmines 30%/30%). **All 18 GM files pass.**
- 2026-11-23 00:05 — m5 started: change folder (party table, raid tiers, solo roles, level selector, Ascended gate) + `Core/InstanceScale` (73 unit tests).
- 2026-11-22 23:53 — m4 Vale world tier committed; test 23 revives the character before the XP step (aggro'd worgs could kill it). **All 17 GM files pass.**
- 2026-11-22 23:11 — Vale world tier works (test 40), test 31 skips a bot-killed Superunique delay; test 23 XP affix check failed once - paused for the owner's usage reset (23:40), uncommitted.
- 2026-11-22 22:40 — Paragon Core tab: any of strength/agility/intellect/stamina (owner: no main-stat guess); addon shows the four. **All 17 GM files pass.**
- 2026-11-22 22:24 — ArpgUI addon: Paragon window (XP bar, 4 tabs, + buttons, free respec, P launcher) over `.paragon` player commands and a hidden `ARPGP|` data line; installed to the client. **All 17 GM files pass.**
- 2026-11-22 22:07 — m4 Paragon points: D3 rotation, spend/respec (free), bonuses Core/Offense/Defense/Utility applied on login and spend; test-unique equip leaves combat first (test 26 flake). **All 17 GM files pass.**
- 2026-11-22 21:29 — m4 Paragon step 1: kill/quest XP at 90 -> Paragon XP (`Paragon/Paragon`, `character_paragon`), curve rounded (float conf), test 40. **All 17 GM files pass**, 70 unit tests. Commits now on branch `arpg`, pushed to origin (owner).
- 2026-11-22 20:29 — Superuniques drop their own Unique (`arpg_superunique_unique`, 6 Uniques shared by theme), native copies of pool rares despawn on sight; test 23 pack `aggro` (neutral worgs). **All 16 GM files pass.** Started m4: change folder + `Core/Paragon` (70 unit tests).
- 2026-11-22 20:15 — m3 3.4 done: Superunique patrol (roam 15 yd) + zone announce; test 30 covers Champion bands 5/20/90. **All 16 GM files pass.**
- 2026-11-22 20:08 — Owner queue done, **all 16 GM files pass**: proc target filter, Superunique respawn delay on any death, roll-at-kill loot plans (names in the loot window), Champion/Unique tag copies (`gen_monster_tags.py`), potions m3b (item script, hotfixes, test 32). Found: Item-sparse hotfixes deliver item changes without a client patch.
- 2026-11-22 19:40 — Owner in game: Uniques OK (Long Road speed, Stormcaller tooltip + Static Field procs), Superuniques fight and drop blues, Unique ladder working (won on Gruff, base in corpse). Wants: roll visible at the kill, Champion/Unique name tags + rare portraits, potions (999 stacks, mana/rejuv). Sell price parked.
- 2026-11-22 19:15 — Drafted change `m3b-potions` (proposal, spec delta, tasks): % of max health heals 10-20% by monster tier, short shared cooldown via client+server DBC. Waiting on owner for cooldown/carry rule.
- 2026-11-22 19:08 — Superunique/Champion casts go at the aggro holder (guards in Goldshire showed it works); test tool `fight` fixates on the character. **All 15 GM files pass.** Owner idea pending: ARPG potions (% heal by monster tier, short cooldown) - change folder after his answers on cooldown and carry cap.
- 2026-11-22 18:58 — m3 3.4 Superuniques (`Monsters/Superuniques`, `.arpg superunique …`, test 31): **all 15 GM files pass**. Owner rule: abilities go at the aggro holder (bot tank included), SPEC 4.3.
- 2026-11-22 15:47 — m3 2.2 Superunique data: 13 Superuniques in Elwynn/Westfall/Dun Morogh (existing rares), 28 spawn points from their creature rows, 2 ability kits (brute/caster); SQL applied to the world DB.
- 2026-11-22 15:41 — m3 3.2 monster affixes: Cold (Chilled aura), Lightning (sparks), Fire (delayed dodgeable death blast), Arcane Caster (interruptible cast, damage = % max health); `.arpg champion make … affix <ids>`, `.arpg champion strike`. **All 14 GM files pass.**
- 2026-11-22 15:28 — **All 14 GM files pass.** Unique drops (boss ladder 20%+20%, test 27), crafting wheel (recipe colour tiers, max-skill +1 affix, crafted Uniques 2%+1%/craft per profession, catalyst flag; `Core/Craft`, `Loot/Crafting`, test 28), Champions step 1 (first-sight 2% roll, band level/mults pinned, minions, soft affixes, orb, green+blue floor, +1 tier loot; `Monsters/Champions`, test 30). clearbags strips worn gear; test 05 starts at 15; DescribeEffects shows auras with no affixes.
- 2026-11-22 14:41 — m3 Uniques step 2: powers fire in combat (Static Field on hit, Long Road +10% above the cap, when-struck absorb, every-Nth-hit, on-heal; per-item cooldowns; Power = max(AP, SP)). Test 26 passes; all 11 GM files pass. Next: Unique drops (boss/Superunique ladder 20%+20%, BALANCE §13) then the crafting wheel.
- 2026-11-22 14:33 — m3 Uniques step 1: `Loot/Uniques` (load, MakeUnique on a droppable base of the slot via the substitution index, power tier + rolled numbers stored in `item_instance_arpg_unique`), 1,422 power tooltip rows + 6 name rows in the client patch, `.arpg test unique`, max 4 affixes on Uniques (`RollRequest.maxCount`, unit test). **All 11 GM files pass.** Next: step 2 = powers fire in combat (effect machinery).
- 2026-11-22 14:25 — **All 10 GM files pass.** m2 4.4 boss loot: items from bosses roll exactly at the loot level's max tier (`RollRequest.tierAtMax`, unit test), god-roll pity every 3rd boss kill (test 25). m3 Unique SQL written (6 powers, T1-T8 template, 6 Uniques, item table); next: Unique game wiring.
- 2026-11-22 14:50 — Owner decided typed blank bases (SPEC 4.1, BALANCE §8c). World loop froze 14:17-14:45 (console QuickEdit selection pause, no crash): new `arpg/scripts/no-quickedit.ps1`, `restart-world.ps1` turns QuickEdit off for the two server windows only.
- 2026-11-22 14:30 — Owner refined blank bases → typed bases (armour type's main stat + Stamina as item data, up to 5 affix lines; Uniques 4 affixes + power line): BALANCE §8c. m3 Core/UniquePower (3 tests, 55 total).
- 2026-11-22 14:20 — Owner saw named 5-line items in game ("... of the Sage/Wind/Swiftness"). m2 4.5 sell value done (`ArpgHooks::ItemSellPrice` for sale AND buyback; test 21 exact). 4.4 boss pity written (`Loot/BossPity`, test 25, rebuild running). Blank-base proposal → BALANCE §8c (needs owner decision).
- 2026-11-22 13:57 — m2 4.10 done: affixed items get a random-suffix id (30000 + highest-tier affix) → 5 lines (slots 8-12) + D2 names ("... of the Titan"); suffix rows in client patch + server DBC (original kept as .blizzard). Test 10 made deterministic (fixed spawns, no far teleport). All 9 GM files pass. Next: 4.5 sell hook (one hook for sell AND buyback price - no gold loop).
- 2026-11-22 13:45 — In game: effect lines show ("Cheat death: heals 20%..."). Suffix probe: a custom random-suffix id makes the client show all 5 slots 8-12 AND append the suffix to the name → task 4.10 (5 lines + D2 names) replaces the slot-7 idea.
- 2026-11-22 13:31 — Resumed. Run from 10:49: **all 9 GM files pass** (zone cap: Northshire scales to 20 for a level 60; loot level: Northshire keeps, Westfall swaps to req 28-33). m2 4.8/4.9 done. Owner: crafting wheel → SPEC 4.8 + m1b tasks 2b.x.
- 2026-11-22 10:50 — Effects test 23 passes in full (procs, lifesteal, thorns, speed aura cap, XP). 4.8/4.9 built: `arpg_zone_level` (263 zones from original quest levels, `gen_zone_levels.py`), scaling cap zone max + 15 (Vale 5840 uncapped), loot level ceiling, loot substitution in the loot window (`ArpgHooks::LootFilled`, `Loot/Substitution`, index from items that really drop), test 24. Unique power design written (BALANCE §8b). Test tools: setup revives dead test chars, handles in-transfer chars. Paused for usage reset.
- 2026-11-22 10:15 — m2 4.3: effect affixes implemented (`Core/AffixEffects` 4 tests, `Loot/AffixEffects`: leech, heal/power on hit, Fire Nova/Chain Lightning/Frost Nova/poison/bleed/crushing blow procs, thorns, struck chain, elite dmg/DR, martyr, Warding, Phoenix, regen, move/cast speed auras, armour %, healer heal->damage, atonement, XP, gold find (new `ArpgHooks::LootMoney`), magic find); tuning in `arpg_affix_effect`; 6 effects not yet active get weight 0; effect display rows in the client patch (57,955 rows).
- 2026-11-22 10:00 — m2 4.7 done: **affixes show natively** - client patch with 23,988 "+N stat" rows (`build-client-patch.py`, ids 60001-83999), roller writes exact display ids into slots 9-12, stats still from AffixStats. Owner confirmed in game (+147 Parry/+168 Stamina/+302 Crit, match=yes). SPEC 4.1: loot substitution with zone ceiling (owner decision) → task 4.8.
- 2026-11-22 09:45 — **Client patch works**: owner found an unlocked 5.4.8 x64 exe (wowmodding.net file 367); audited (18 bytes in 6 spots, no new code, Defender clean). With a plain DBC in `wow-update-enUS-20000.MPQ` the changed row 74 and new rows 5300/60000 all show on tooltips. start-stack launches `Wow-64-all.exe`. m6 unblocked.
- 2026-11-22 09:30 — MPQ spike parked after 9 in-game rounds: archive now matches Blizzard's in every measurable property and StormLib applies it, but Wow-64.exe crashes reading any non-Blizzard archive data → needs an unlocked exe. StormLib built from source (arpg/tools/bin/StormLib). Probe removed. Next: m2 4.5 sell hook.
- 2026-11-22 08:55 — MPQ spike, part 2 (with owner in game): Wow-64 loads `wow-update-enUS-18299.MPQ` (plain DBC crashed it on Enter World = it reads our file); Blizzard update entries are `PTCH` patches; WDBX's StormLib can't write them. Found + fixed: client hides enchant slot 8 (reforge) → native affixes use slots 9-12, probeitem uses 9; all 7 GM files pass.
- 2026-11-22 08:05 — m2 4.6 spike done: Wow-64.exe loads no custom MPQ (wow-update-*/patch-* names, v2/v4; verified with Restart Manager - earlier "loaded" hits were Defender scans). In game: native affix lines show (+1 Agility/+1 Stamina on a rolled robe). Probe files removed from the client.
- 2026-11-22 07:38 — **Owner logged in with the real client** (m0 4.1): `Wow-64.exe` from his Client download (20-byte private-server patch) uses classic login (capture: challenge build 18414, proof OK). start-stack now launches it and rewrites Config.wtf to realmlist-only before each start.
- 2026-11-22 07:35 — Real-client login diagnosed with a logging relay: Stormforge exe forces Battle.net 2.0 login (`arpgadmin@`), authserver speaks classic only → blocker (stock 5.4.8 exe needed, or a bnet2 port). Config.wtf back to realmlist only; authserver log level restored.
- 2026-11-22 07:25 — Real client: Battle.net error #2. Cause: Config.wtf portal had no port (SF client defaults elsewhere; Stormforge used host:1118). Fixed: SET portal "127.0.0.1:3724".
- 2026-11-22 07:15 — m2 4.6 spike: client update MPQs are binary-diff chains → patches carry full files. Probe `wow-update-enUS-18414.MPQ` (patched SpellItemEnchantment.dbc + row 60000) built + installed in the client; `.arpg test probeitem` added; all 7 GM files pass. m3 Core `SuperuniqueRotation` (4 tests, 41 total). SPEC 4.10: living AH plan.
- 2026-11-22 07:06 — m2 4.1d done: affix stats count on the character (hook `ArpgHooks::ItemBonuses` in `Player::_ApplyItemBonuses`, `Loot/AffixStats`, in-memory cache, per-character applied set). New `.arpg test equip/unequip`, `.arpg loot applied`; 22-affix-stats passes (exact). All 7 GM files pass.
- 2026-11-22 07:06 — m3 pulled forward: change folder, `Core/MonsterBands` (7 unit tests, 37 total pass), `arpg_monster_band`/`arpg_monster_affix` SQL applied. Bot-affix plan added to SPEC 4.10.
- 2026-11-22 06:50 — Rebuild with `.arpg test clearbags` OK; all 6 GM files pass; live rolls match BALANCE §16 (L30 Titan T2=7, L90 Swift T4=420). World running, bots on.
- 2026-11-22 06:50 — Owner: calibrate affixes to real items. `blue_stats.py` measured blues per level: main line = 43% of B, secondary 34%, stamina 50% (steady at all levels). Stat affixes now T1 30–45% → T5 85–100% of a blue line (was 6–9% → 18–22% of B, ~2× weaker); SQL regenerated + applied, GM tests pass. Low-level floor question closed. Added `.arpg test clearbags` (Arpgtest's bags were full). SPEC 4.1 + BALANCE §16 updated.
- 2026-11-22 05:38 — m2 4.1c: affixes roll on new items (hook live). **6 GM files pass** (new 21-affix-loot). Sample: L90 epic robe → of the Titan T3=239, of the Wind T3=236, Deadly T3=219; L12 green → +1 values (floor proposed in BALANCE §15).
- 2026-11-22 04:37 — m2 4.1b: native enchant index (30 unit tests, 5 GM files pass). Measured client coverage: main-stat enchants only 1-46 → decision: all affix stats applied server-side at exact value, native slot only within ±5%, tooltips via ArpgUI/patch; MPQ spike (4.6) priority up. design.md + SPEC updated.
- 2026-11-22 03:2x — m2 4.1a: design.md (roll in OnItemPickup for loot/quest/craft sources; native stat affixes via nearest SpellItemEnchantment in PROP slots, all affixes in item_instance_arpg_affix). Upstream hook `ArpgHooks::ItemPickup` added in ScriptMgr::OnItemPickup (// ARPG:, CODEMAP updated). Not built yet.
- 2026-11-22 03:07 — m2 4.2 done: **5 GM test files pass** (new 20-affix-budget). B at 90 chest 1710 → T5 main-stat affix ≈ 310-375 (≈1/3 of a 463 chest's base stat).
- 2026-11-22 03:0x — m2 4.2 B budget: Core/LevelCurve (3 tests, 28 total pass), Loot/Budget, `.arpg loot budget`, 20-affix-budget.gmtest. First build failed on a header-order error (ItemPrototype.h not self-contained -> include ObjectMgr.h); old binary restarted by the script; retrying (compile-check first).
- 2026-11-22 01:4x — m2 3.1: affix tables (48 affixes, 240 tiers) from a generator (`modules/mod_arpg/sql/tools/gen_affix_sql.py`), pity table; applied. Next: 4.2 B budget, 4.1 item-creation hook.
- 2026-11-22 01:34 — rebuild-and-test: build + unit + server + **4 GM test files pass** (smoke, test tools live, world scaling, professions). Fixed kit bugs: gm.ps1 crashed on non-XML SOAP faults; runner waited a fixed 25 s for login (now waits for LOGIN-OK); tests require `(online)`.
- 2026-11-22 — Added rebuild-and-test.ps1 (unattended dev loop) + 05-test-tools.gmtest; Core/AffixValue (4 tests; 25 unit tests pass). First rebuild-and-test run in progress.
- 2026-11-22 00:58 — Overnight pipeline finished: 301 characters online in 51 zones; all stages OK.
- 2026-11-22 — Early game (BALANCE §14, SPEC 4.3, TESTING C1-C4): Champion/Superunique level bands (gentle at 1-14, full at 35/60), soft affixes only below 15, affix damage as % max health, health orbs 20%/40%.
- 2026-11-22 01:1x — m2-affix-loot change folder created. Event recorder + `.arpg test events/pack` written (compile check running). Core/AffixRoll + 6 rule tests: 21 unit tests pass.
- 2026-11-22 00:57 — Pipeline: arpg build OK, final OK (bots on, navmesh walk), **all GM tests pass** (smoke, world scaling live, professions 11/11). Bots stage counting.
- 2026-11-22 — mmaps done in 28.6 min (6744 tiles). Pipeline building mod_arpg; my parallel build collided with it (tlog lock) - pipeline's build continues. 10-world-scaling.gmtest extended (levels 30/60/85/90, offsets, cap); TESTING scaling matrix W/D/R/P/S.
- 2026-11-22 — TESTING §3c test catalogue (owner rules: trust engine procs, no statistical rate tests, force outcomes via config/counters, every feature ships unit + gmtest + scenario where it matters; coverage table per feature).
- 2026-11-22 — CLAUDE.md: "Autonomous work and the scheduler" rules (resumable scripts, CronCreate check-ins every session, no blocking, one build at a time). m2 started test-first: Core/Pity (ladder, god-roll pity, Ascended tiers) — 15 unit tests pass (standalone build). BALANCE: Superunique pity = avg 5-6 kills, max 19.
- 2026-11-22 — BALANCE §10-13 + SPEC: healers solo (knob 1.6, Radiant/Zealous/Atonement/Martyrdom, healer Uniques), dungeon level selector, Paragon-gated Ascended tiers T6-T8, pity ladder 20%+20%/run (guaranteed run 5). TESTING §3b: dungeon/raid scenario matrix (headless + SOAP probes, loot sim). Fixed m1 compile error (getMSTimeDiff).
- 2026-11-22 — docs/BALANCE.md (BrM vs Rogue god rolls, solo dungeon math, raids as Paragon-gated endgame tiers, tiered Uniques, gold). Condensed rates in write-confs (move 1.15, drops 2/2/1.5, gold 1.5, skill gain 2, gather XP 3, 11 professions). SPEC updated. m1b server part done (config) + `.arpg test learnall`. Smoke passed (headless LOGIN-OK).
- 2026-11-22 — m1 started: mod_arpg skeleton, arpg.conf, .arpg commands, world scaling, unit tests (pass). Upstream touches: ArpgHooks.h, Creature.cpp SelectLevel hook, root CMake test line. SPEC: XP 1.5x, affix pool v2, companion roles.
- 2026-11-22 — First full build OK (worldserver + authserver, 0 errors) with capped parallelism.
- 2026-11-22 — Decision (owner): bots ON for play now (300), off for ARPG tests; SPEC + CLAUDE.md updated. Added start-stack.ps1 + desktop shortcuts (Start / Stop). Pipeline relaunched with final stage bots on + bots stage.
- 2026-11-21 — Added restart-world.ps1 (4.3), new-account.ps1, overnight.ps1; client junctions dbc/maps/vmaps/mmaps/cameras/Buildings → ServerData\data; Config.wtf → 127.0.0.1. Overnight run launched, Claude check-ins every 30 min.
- 2026-11-21 — Owner closed apps to free memory. MySQL user `arpg` + 4 DBs created; ci-playerbot dumps (sha256 OK) imported. Added write-confs.ps1.
- 2026-11-21 — Kit committed (dc18b649, not pushed); upstream dry run clean. Build command capped in CLAUDE.md, update-upstream.ps1, VS Code F7.
- 2026-11-21 — First configure OK (OpenSSL 3.0.22, Boost 1.87, MySQL, Playerbots). First build `--parallel` failed: out of memory (C3859 PCH); rerun capped at /m:2 × /MP 6.
- 2026-11-21 — Tools verified (sigs/hashes, Defender scan, Boost+OpenSSL+MySQL smoke build). Decision: Boost 1.84 → 1.87.0 (upstream CI); SPEC updated. Fixed `,vscode`→`.vscode`, OpenSSL lib paths, setup-tools.ps1 (OpenSSL/Boost/client detection), non-ASCII in update-upstream.ps1 (PS 5.1 parse error); tools → `arpg/tools/bin`; upstream remote added.
- 2026-11-21 — Handover to Claude Code. Bots moved to the end (m7). Boost 1.84 chosen. setup-tools.ps1 Python detection fixed.
- 2026-11-21 — Repo cloned, kit copied in. Tools check: Git, CMake, MSVC, MySQL 8.0.45, Node, OpenSpec OK.
- 2026-11-18 — Affix pool v1 drafted in the spec Doc; loot pet + filter, all professions, 5-min Superunique respawn added.
- 2026-11-18 — Added update-upstream.ps1 and the upstream sync rules.
- 2026-11-15 — Spec agreed; kit created (setup script, OpenSpec layout, CODEMAP, TESTING, SOAP test runner).
