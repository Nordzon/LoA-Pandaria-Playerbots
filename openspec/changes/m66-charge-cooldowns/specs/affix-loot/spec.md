## ADDED Requirements

### Requirement: Cooldown affixes count for charges
"-X% ability cooldowns" SHALL shorten the recharge time of spells with charges by the same capped percentage as ordinary cooldowns.

#### Scenario: Hand of Gul'dan at 13%
- **WHEN** a character with 13% cooldown reduction spends a charge of a 15 s recharge spell
- **THEN** the charge is back after 13.05 s, and the next one 13.05 s later (test 88b)

#### Scenario: Tooltip
- **WHEN** that character looks at a spell's tooltip with ArpgUI on
- **THEN** its cooldown or recharge shows the shortened time in green (owner check EE)

### Requirement: Pets leave friendly creatures alone
A player's pet, guardian or companion SHALL NOT attack a creature that is friendly to its owner or belongs to a reputation faction
the owner is not at war with.

#### Scenario: Kayra Longmane
- **WHEN** a Wild Imp is sent at Kayra Longmane
- **THEN** it does not attack her, while it attacks an Umbrafen Oracle (test 88c)
