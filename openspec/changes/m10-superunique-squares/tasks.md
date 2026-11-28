# Tasks: m10-superunique-squares

## 1. Squares
- [x] 1.1 `Core::SquareAbandoned` + unit test (squares reuse `CampKey` / `CampWantsChampion`)
- [x] 1.2 Superuniques: square slots beside the zone's own (`SquareSpot`, `FreeSquare`, left-behind despawn), settings
      `Arpg.Superunique.SquareSize/SquareRespawn/SquareLeave`; `.arpg superunique info` shows the square
- [x] 1.3 GM test 69; 00-smoke keeps squares off during the run
- [x] 1.4 Full run (ALL OK 01:45, 43 GM files)
- [ ] 1.5 Owner check (OWNER-CHECKS L)

## 2. Monster tuning
- [x] 2.1 `Arpg.Scale.LevelBelowMin` -1 (one above .. four below), negative allowed; unit test
- [x] 2.2 write-confs: `Rate.Creature.Aggro` 0.6, `CreatureFamilyAssistanceRadius` 6, `CreatureFamilyFleeAssistanceRadius` 18
