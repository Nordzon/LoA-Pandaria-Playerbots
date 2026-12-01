# quest-loot

## Requirements

### Requirement: Quest chain ends give a scaled blank
Completing the last quest of a chain of 5+ quests in one zone SHALL give the real player, on top of the quest's rewards, a
blank base of the quality in `arpg_quest_chain_reward` (blue; epic for the longest chain per faction of each zone whose
range starts above 80), at the player's level capped at the quest zone's max level, rolled with the full affix count.
A quest SHALL count toward one chain end only (longest chains first), so branches off one line do not each pay out.
Dailies, weeklies, repeatables, class, profession, PvP and raid quests SHALL NOT be in the table. Gear blanks SHALL use the
class's armour type at the player's level (Death Knights: mail before 40).

#### Scenario: Blue capped at the zone
- WHEN a level-30 character completes a listed chain end of a zone whose max level is 10
- THEN a blue blank of the level-10 bracket arrives and the event says "quest chain reward ... quality=3 level=10" (GM test 74)

#### Scenario: One reward per line
- WHEN the Coldridge Valley chain ends are looked up
- THEN the branch ends 182 and 3361 are not chain ends and the valley's last quest 24492 is, with chain=11 (GM test 74)

#### Scenario: Purple capstone
- WHEN a level-90 character completes the capstone chain end of a Pandaria zone
- THEN an epic blank at level 90 arrives (GM test 74)

#### Scenario: Not a chain end
- WHEN a character completes a daily quest or a quest not in the table
- THEN no chain reward is given (GM test 74)

#### Scenario: Level and slot rules
- WHEN the reward level and slot are computed
- THEN the level is min(player level, zone max level) (no cap for an unknown zone) and the slot comes from the fixed list,
  off hand only when one is worn (unit tests questchain_*); a level-6 Death Knight's armour is mail (unit test blanks)
