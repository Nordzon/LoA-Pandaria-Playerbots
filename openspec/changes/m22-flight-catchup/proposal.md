# m22-flight-catchup

## Why
Owner 2026-12-08: "when our players get a path in advance of opening everything along the way - we just grant the other paths
for all lower level zones. So there's no 'you have to walk the walk to open the flight paths'."

## Scope
- Learning a flight path (talking to a flight master) also learns every flight path of the character's faction on the same
  continent whose zone starts at a lower level than the zone of the new path (zone ranges = our `arpg_zone_levels`).
- At login the same is applied to the paths the character already knows (characters from before this change catch up).
- One chat line says how many were added. `Arpg.Taxi.CatchUp` = 1 on, 0 off.
- Core: one hook `ArpgHooks::TaxiNodeLearned` in `WorldSession::SendLearnNewTaxiNode`.
