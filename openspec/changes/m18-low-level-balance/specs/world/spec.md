## MODIFIED Requirements

### Requirement: Overland monster level band
Overland monsters scaled to a real player SHALL take a level from player level +2 to player level -1 (never below their own),
with `Arpg.Scale.HealthMod` / `DamageMod` (1.1) on health and damage.

#### Scenario: Level 20 in Ashenvale
- WHEN a level 20 character walks into a camp of level 18-20 monsters
- THEN they scale to levels 19-22 with 10% more health and damage than core stats for that level
