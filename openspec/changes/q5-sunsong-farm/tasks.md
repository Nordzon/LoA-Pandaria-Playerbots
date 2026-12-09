- [x] 1. Research: crop states and fixes from the client spell data (design.md); plot unlock steps stay a default to verify in game.
- [ ] 2. SQL: `arpg_farm_crop`, `arpg_farm_plot_pos` (16 anchors), `arpg_farm_unlock` (world); `arpg_farm_plot` (characters);
      `spell_script_names` + spellclick rows. Idempotent files.
- [ ] 3. `Core/Farm` state machine + unit tests (grow, problem / plump rolls, fix, harvest, unlock count).
- [ ] 4. `World/Farm`: load tables, per-character state, summon / despawn plots on entering / leaving Sunsong Ranch, growth tick.
- [ ] 5. Spell scripts: Till, Plant (+ plant credit), Harvest (state back to tilled), Watering Can, Bug Sprayer, Dented Shovel;
      spellclicks for the pull-type fixes.
- [ ] 6. Learn and Grow tutorial (EZ-Gro credits 59985 / 59990 / 59987, item 80314) on top of the same plots.
- [ ] 7. A Second Hand (59674). (Weed War 30052 is not the farm: Gai Lan's field, Chen's storyline - stays in QUEST-BACKLOG.)
- [ ] 8. `Arpg.Farm.*` config + `.arpg reload`; GM command `.arpg farm`; GM test 85-farm.
- [ ] 9. Re-run the quest audit: the farm quests leave "broken"; move them to QUEST-BACKLOG "Fixed". Full run green, commit.
- [ ] 10. Owner check in game (OWNER-CHECKS), archive.
