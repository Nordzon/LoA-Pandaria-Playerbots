## ADDED Requirements

### Requirement: Vehicle quests hand out their vehicle
A quest whose objective is done from a vehicle (turret, demolisher, boat, flying mount) SHALL give the player that vehicle
while the quest is in the log, and the vehicle's action bar SHALL do what the quest asks (damage and kill credit to the
rider). Targets the quest sends you after SHALL be visible to the player.

#### Scenario: Demolisher for To Battlescar!
- WHEN the player accepts 26082 from General Grebo (or picks "I need a Krom'gar Demolisher" while it is in the log)
- THEN the player sits in a Krom'gar Demolisher they drive, with Hurl Boulder and Ram, and kills count for the quest

#### Scenario: Boat for Drive-By Piracy
- WHEN the player has 26649 and asks the Bloodsail Oarsman for a boat
- THEN the player steers a Bloodsail Attack Boat whose "Fire!" kills Venture Co. Oil Workers for the quest

#### Scenario: Wind rider for The Final Voyage of the Brashtide
- WHEN the player has 26697 and asks Kebok for a wind rider
- THEN the player flies a Bold Wind Rider, sees the Brashtide fleet, and each handbomb hit on a crewman or attack boat
  kills it and counts for the quest

#### Scenario: Leaving the vehicle
- WHEN the player steps out of one of these summoned vehicles
- THEN the vehicle disappears a few seconds later

#### Scenario: Static gun with a quest
- WHEN the player has 24939 and clicks a Northwatch Shore Battery
- THEN the player sits in it and "Fire!" sinks Rageroar Rowboats for the quest

#### Scenario: Ride nobody hands out
- WHEN the player has 26074 and picks the balloon option at Overlord Krom'gar
- THEN the ride counts and a flight takes the player to the Sludgewerks
