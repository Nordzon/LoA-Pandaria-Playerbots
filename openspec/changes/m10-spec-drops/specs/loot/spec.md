## ADDED Requirements
### Requirement: Spec-weighted drops
A real player's gear drop SHALL be swapped to the player's spec main stat and class armour type `Arpg.Loot.SpecDropPct` % of the
time, to another main stat of the class `Arpg.Loot.ClassDropPct` %, and otherwise stay as dropped.

#### Scenario: Warrior gets plate Strength
- WHEN a level 90 Warrior's leather Agility chest is planned with SpecDropPct 100
- THEN it becomes a plate Strength chest of the same quality near the loot level

### Requirement: Heal proc cooldown
Each heal proc effect SHALL proc at most once per `Arpg.Affix.HealProcCooldown` ms (single target) or `HealNovaCooldown` ms (nova).

#### Scenario: Cooldown
- WHEN a nova procs
- THEN the same nova cannot proc again within 1 second (manual check)
