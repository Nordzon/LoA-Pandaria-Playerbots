## ADDED Requirements
### Requirement: Quest item drop floor
Quest-only items that a creature, object, container or pickpocketing drops with a stock chance of 1% to 30%, listed directly and
ungrouped, SHALL drop at 30%; higher chances and stray rows under 1% stay as they are.

#### Scenario: Bonechewer Blood
- WHEN the SQL is applied and the world restarted
- THEN Bonechewer Blood (stock 20%) is at 30% on all four orcs that carry it, and the stock value is kept in arpg_quest_drop_floor