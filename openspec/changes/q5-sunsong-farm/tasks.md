- [x] 1. Research: crop states and fixes from the client spell data (design.md); plot unlock steps stay a default to verify in game.
- [x] 2. SQL: `arpg_farm_crop`, `arpg_farm_plot_pos` (16 anchors), `arpg_farm_unlock` (world); `character_arpg_farm_plot` (characters);
      `spell_script_names` + spellclick rows. Idempotent files.
- [x] 3. `Core/Farm` state machine + unit tests (grow, problem / plump rolls, fix, harvest, unlock count).
- [x] 4. `World/Farm`: load tables, per-character state, summon / despawn plots on entering / leaving Sunsong Ranch, growth tick.
- [x] 5. Spell scripts: Till, Plant (+ plant credit), Harvest (state back to tilled), Watering Can, Bug Sprayer, Dented Shovel;
      spellclicks for the pull-type fixes.
- [x] 6. Learn and Grow tutorial (EZ-Gro credits 59985 / 59990 / 59987, item 80314) on top of the same plots.
- [x] 7. A Second Hand (59674): parked, no quest giver in the DB (offered at Tillers Best Friend), needs gossip on the 10 Tillers + a farm-hand NPC; row in QUEST-BACKLOG. (Weed War 30052 is not the farm: Gai Lan's field, Chen's storyline - stays in QUEST-BACKLOG.)
- [x] 8. `Arpg.Farm.*` config + `.arpg reload`; GM command `.arpg farm`; GM test 85-farm.
- [x] 9. Re-run the quest audit: the farm quests leave "broken"; move them to QUEST-BACKLOG "Fixed". Full run green, commit.
- [ ] 10. Owner check in game (OWNER-CHECKS-QUESTS BK), archive.
