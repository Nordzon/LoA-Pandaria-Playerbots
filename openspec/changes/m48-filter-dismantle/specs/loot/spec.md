## ADDED Requirements
### Requirement: Loot filter dismantles
A loot filter rule with the action `dismantle` SHALL take a matching item out of the loot and give the character the Salvaged Essence the companion's Salvage would give for it. It SHALL NOT match items that can't be salvaged; quest items and Uniques SHALL stay protected.

#### Scenario: A green with affixes
- **WHEN** the first matching rule is `quality<=3 gear=1 -> dismantle` and a green with affixes drops
- **THEN** the item is gone from the loot and its essences are in the bags (or the mail when the bags are full)

#### Scenario: An item without affixes
- **WHEN** a grey item drops and the next rule is `quality<=0 -> sell`
- **THEN** the dismantle rule is skipped and the item is sold

#### Scenario: Choosing it in the addon
- **WHEN** the player opens "New rule..." and cycles "Then"
- **THEN** "dismantle (essences)" can be chosen and the added rule reads "dismantle" in the list
