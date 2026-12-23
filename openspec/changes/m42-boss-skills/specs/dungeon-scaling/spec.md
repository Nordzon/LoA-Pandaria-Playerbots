## ADDED Requirements

### Requirement: Boss skills in low-level dungeons
Bosses of 5-man dungeons whose original level is at most `Arpg.BossSkill.MaxLevel` (60) SHALL use a quick interruptible ground skill, a
slow ground skill that can't be interrupted and a Lob in turn, one per instance every 8-12 s, unless a bot is in the dungeon.

#### Scenario: The rotation
- WHEN a real player fights Skum alone
- THEN Skum uses quick, slow and Lob in that order (`98-boss-skills.gmtest`)

#### Scenario: Interrupts
- WHEN the quick skill is interrupted
- THEN it does no damage; the slow skill goes off anyway

### Requirement: Minimum boss melee damage
Those bosses SHALL swing with a damage multiplier of at least `Arpg.Dungeon.BossMinDamage` (6) at any party size.

#### Scenario: A soft boss
- WHEN a character stands before Skum (multiplier 2.2)
- THEN its melee damage carries a factor of about 2.7

### Requirement: One level step for creature spells
A scaled dungeon creature's spell without a scaling class SHALL change with level only by the dungeon scaling's level step.

#### Scenario: Old caster at 90
- WHEN Lady Anacondra's bolt hits a level-90 character who is alone
- THEN it takes a few percent of its health, as at level 20
