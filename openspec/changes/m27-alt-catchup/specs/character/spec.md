## ADDED Requirements

### Requirement: Level up an alt to the account's level from the companion
While `Arpg.AltCatchUp.Enable` is 1, the companion SHALL offer a real player "Raise to level N" for every N that is a multiple of
`Arpg.AltCatchUp.Step` above the character's level and not above the account's highest level (the highest level among the
account's other characters, capped at the server's maximum level), plus the account's highest level itself. Choosing one SHALL
raise the character to N the way `.character level` does (spells, talents and skills for N, XP 0). Levels SHALL never go down.

#### Scenario: Priest from level 1 on an account with a level 47
- WHEN a level 1 character's account has another character at level 47
- THEN the options are levels 5, 10, ..., 45 and 47

#### Scenario: Raising
- WHEN the player picks level 20 and confirms
- THEN the character is level 20 with 0 XP

#### Scenario: Nothing higher on the account
- WHEN no other character on the account is above the character's level
- THEN no level option is offered and a level request is refused

### Requirement: Copy flight paths from another character on the account
While `Arpg.AltCatchUp.CopyTaxi` is 1, the companion SHALL list the account's other characters as `Name (Class) Level XX`;
picking one SHALL teach this character every flight path the other one knows that this character's faction can use, then run
the flight-path catch-up (m22), and tell the client.

#### Scenario: Copy from a character of the same faction
- WHEN a character with no flight paths copies from an account mate who knows the Alliance starting paths
- THEN the character knows those paths and the reply counts them

#### Scenario: Other faction's paths
- WHEN the source character knows paths that only the other faction can use
- THEN those paths are not copied
