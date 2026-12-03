## ADDED Requirements

### Requirement: Crafting stations on the fly
The companion SHALL set up, next to the player, the crafting stations (spell focus objects) the player's professions need,
so recipes that need a forge, anvil, cooking fire, alchemy lab, moonwell or another station work anywhere. A station SHALL
disappear after `Arpg.Stations.IdleSeconds` without a craft that needs it.

#### Scenario: Smelting in the wild
- WHEN a miner picks Workstations > Forge from the companion
- THEN a forge stands a few yards in front of them and Smelt Copper finds it

#### Scenario: All stations at once
- WHEN the player picks "Set up all of mine"
- THEN every station their professions use stands in a fan in front of them; picking it again moves them, it does not add more

#### Scenario: Unused station packs up
- WHEN no craft that needs a station happens for the idle time
- THEN the station is gone; a craft that needs it before then resets the timer

### Requirement: Profession tools on request
The companion SHALL hand out the tools of the player's professions (hammer, jeweler's kit, rod, inking set, spanner,
micro-adjustor, philosopher's stone, pick, knife, pole) that the player does not carry.

#### Scenario: Missing tools
- WHEN a player with every profession and empty bags picks "Profession tools"
- THEN each missing tool arrives once, and the option then has nothing left to give
