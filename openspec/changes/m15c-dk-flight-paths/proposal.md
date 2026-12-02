# m15c-dk-flight-paths: level-1 Death Knights discover flight paths

## Why
Owner 2026-12-03: "my worgen has ALL flight paths across the continent available". The core (PlayerTaxi::InitTaxiNodesForLevel)
gives every Death Knight all old-continent flight paths at each create / login / level-up, a rule for level-55 DKs. Ours start
at level 1 (m15), so the whole network was open from the start.

## Scope
- New hook `ArpgHooks::ClassTaxiNodes` (upstream touch in PlayerTaxi.cpp + ArpgHooks.h): mod_arpg skips the DK class rule while
  `Arpg.DK.LevelOne` is on. Faction defaults (capitals, start hubs) stay.
- Nodes already saved on a character stay. Owner's Moyrok was reset to the Alliance defaults by emptying his saved mask offline.
- `.arpg dk info` reports `taxi_nodes=`; test-dk GM tests 75a/b/c check a new DK knows fewer than 30.
