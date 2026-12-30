## ADDED Requirements
### Requirement: No weak blues
A blue or purple drop below `Arpg.Loot.WeakPct` % of a usual blue's item level SHALL become the blank of its slot and main stat.
#### Scenario: Caster one-hander at 70
- WHEN a blue one-hander drops for a level 70 Warlock
- THEN it is an item level 115 Intellect weapon, not the item level 62 Hardened Steel Warhammer
#### Scenario: Usual blue
- WHEN the drop's item level is at least that share of a usual blue
- THEN it stays the item it is
