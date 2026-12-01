# characters

## Requirements

### Requirement: Death Knights start at level 1
A new Death Knight SHALL start at level 1 without a level-55 character on the realm: Horde races at Deathknell, Alliance
races in Coldridge Valley, Pandaren on the Wandering Isle, wearing the race's Warrior outfit, with only the spells whose
`arpg_dk_spell_level` level it has reached; Plate Mail SHALL come at 40.

#### Scenario: Created per start
- WHEN an Undead, a Dwarf and a Pandaren Death Knight are created and log in
- THEN each is level 1 at its start zone, wears Warrior starter gear, has no Acherus item, knows Plague Strike but not Death
  Grip (test-dk.ps1, arpg/tests/dk/75a-c)

#### Scenario: Levels
- WHEN the Death Knight reaches 12 and then 40
- THEN Death Grip is known at 12, Death Gate and plate at 40, and no spell is known before its level (75a)

### Requirement: Deathknell class steps are skipped for Death Knights
A Death Knight turning in "Scourge on our Perimeter" SHALL have the Warrior class steps (3095, 24969) counted as done
without rewards and SHALL get "Novice Elreth" (28651) in its log.

#### Scenario: Skip
- WHEN 26801 is rewarded
- THEN events "dk skip quest=3095", "dk skip quest=24969", "dk add quest=28651" follow (75a)

### Requirement: No Death Knight spell before its level
A Death Knight SHALL NOT know or carry the aura of a spell before its `arpg_dk_spell_level` level, including Frost Presence
that the core casts on every new Death Knight; it is checked at login and on every level change.

#### Scenario: New Death Knight
- WHEN a new Death Knight logs in at level 1
- THEN `.arpg dk info` shows presence_aura=none and kit_early=0 (test-dk.ps1, arpg/tests/dk/75a-c)

### Requirement: Pandaren Death Knights start the Wandering Isle questline
A new Pandaren Death Knight SHALL start like the Pandaren Warrior: "Much to Learn" (30045) in its log at first login, the
Trainee's Sword taken away and won back in "The Lesson of the Iron Bough" (30038), both quests open to Death Knights, and the Warrior's weapon-rack phase (592) shown to Death Knights.

#### Scenario: First login
- WHEN a Pandaren Death Knight is created and logs in
- THEN quest 30045 is in its log and it has no item 73210 (test-dk.ps1 pandaren)
