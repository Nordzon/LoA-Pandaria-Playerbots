## ADDED Requirements
### Requirement: Salvaged Essence for quests
A real player SHALL receive `Arpg.Quest.Essence` Salvaged Essence for a quest handed in; full bags send it by mail.
#### Scenario: Ordinary quest
- WHEN a player hands in a quest
- THEN 10 Salvaged Essence arrive with the quest's own rewards
#### Scenario: Unlimited repeatable
- WHEN a repeatable quest that is not daily, weekly or monthly is handed in again before the daily reset
- THEN it gives its normal rewards and no essence, and the player is told so
#### Scenario: Daily quest
- WHEN a daily quest is handed in
- THEN it pays every time

### Requirement: Back pay
A character's first login with the feature SHALL pay `Arpg.Quest.Essence` for each quest on its done list, once.
#### Scenario: One time only
- WHEN the character logs in again
- THEN nothing more is paid
