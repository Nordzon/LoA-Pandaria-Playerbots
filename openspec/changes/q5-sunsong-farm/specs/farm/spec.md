## ADDED Requirements

### Requirement: Each character has their own farm plots at Sunsong Ranch
The server SHALL show a character their own unlocked farm plots at the 16 Sunsong Ranch plot spots while they are in Sunsong
Ranch, each plot in the state saved for that character, and SHALL remove those plots when the character leaves or logs out.

#### Scenario: Plots appear on arrival
- **WHEN** a character with 4 unlocked plots enters Sunsong Ranch
- **THEN** 4 plot creatures appear at the first 4 plot spots, showing the saved state of each plot

#### Scenario: State survives a relog
- **WHEN** a character plants a crop, logs out and logs back in at the ranch
- **THEN** the plot shows the same crop at the same growth stage

### Requirement: Plots go through till, plant, grow and harvest
A plot SHALL go Untilled -> Tilled (Till Soil) -> Growing (Plant <crop> seeds) -> Ripe, Plump or a problem state after
`Arpg.Farm.GrowMinutes` -> Tilled again after the harvest. A problem state SHALL need its fix before the crop can be harvested.

#### Scenario: Planting gives the crop credit
- **WHEN** a character with "The Cabbage Test" (31669) uses Green Cabbage Seeds on a tilled plot
- **THEN** the plot shows Growing Green Cabbage and the quest's "Green Cabbage Credit" (65479) is complete

#### Scenario: A grown crop can be harvested
- **WHEN** the grow time has passed and the crop is Ripe and the character clicks it
- **THEN** the character gets the produce and the "Harvest <crop> Credit", and the plot becomes Tilled Soil

#### Scenario: A problem must be fixed first
- **WHEN** a crop grew into Parched <crop>
- **THEN** it cannot be harvested until the character waters it with the Rusty Watering Can, after which it is Ripe

### Requirement: More plots unlock through Tillers quests
The number of plots SHALL be `Arpg.Farm.StartPlots` plus the plots listed in `arpg_farm_unlock` for every quest the character
has completed, at most 16.

#### Scenario: A quest opens more plots
- **WHEN** a character completes a quest listed in `arpg_farm_unlock` with 4 plots
- **THEN** the next time they are on the ranch, 4 more plots appear
