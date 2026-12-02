## MODIFIED Requirements
### Requirement: Loot companion picks up every kill
The loot companion SHALL queue the corpse of every creature the player kills, including a creature it looted before that
has since respawned (creatures keep their GUID across respawns).

#### Scenario: Respawned mob killed again (manual check, OWNER-CHECKS AN)
- WHEN the player kills a mob, the companion loots it, the mob respawns and the player kills it again
- THEN the events show "lootpet respawned corpse=<entry>" and "lootpet queued corpse=<entry>", and the corpse is looted
