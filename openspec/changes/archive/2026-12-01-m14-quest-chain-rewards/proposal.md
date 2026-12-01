# m14-quest-chain-rewards

## Why
Owner 2026-12-01: "make it so that any chain of 3+ quests gives Blue rewards at the end (of our cool blank bases). I want to
motivate people to finish zones so ideally every end quest with min level 80 or lower gives the player a level appropriate
(scaled) Blue up to the max level of the zone per our changes and each zone that is 80+ has a quest chain that ends with a
level appropriate Purple from ours. ... Make sure there's no exclusivity in these quests - any class can do them. Dailies,
professions quests and the like stay as-is."

## Scope
- **Which quests** (generator `sql/tools/gen_quest_chain_rewards.py`, reads the world DB, writes `arpg_quest_chain_reward`):
  a chain = quests linked by `PrevQuestID` (>0), `NextQuestID` and `RewardNextQuest` **inside one zone** (QuestSortID), so a
  zone's chain ends in that zone and isn't swallowed by the breadcrumb into the next zone. A quest is a chain end when no
  quest of its zone follows it and the longest path leading to it is 3+ quests.
- **Left out:** dailies / weeklies, repeatables, class quests (AllowableClasses), profession quests (RequiredSkillID,
  profession sorts), anything not filed under a zone (QuestSortID <= 0: class, profession, holiday, misc sorts), PvP and raid
  quests, deprecated / unused quests. Any class can do every rewarded quest.
- **Blue:** every chain end gets a blue blank base (ours, `arpg_blank`) with the full blue affix roll.
- **Purple:** in each zone whose range starts above 80 (`arpg_zone_level.min_level >= 81`: Cataclysm + Pandaria), the
  longest chain per faction (Alliance / Horde / both) ends with an epic blank instead.
- **Level:** the player's level, capped at the quest zone's max level (`arpg_zone_level`) - an Elwynn chain at 90 gives a
  level-10 item, as the owner asked ("up to the max level of the zone").
- **Slot:** a random gear slot (head, neck, shoulders, back, chest, wrists, hands, waist, legs, feet, finger, main hand; off
  hand when one is worn); armour of the class's type; the spec's main stat; weapons copy the worn main-/off-hand type.
- **Delivery:** on the quest reward (PlayerScript::OnQuestRewarded), real players only, into the bags (mail when full), on
  top of the quest's own rewards. Chat line: "Chain complete: <item link>".
- **Hint:** the rewarded quests' text says so ("Chain reward: a Blue/Epic item at your level."), at accept and turn-in.
- Numbers: `Arpg.Quest.ChainRewards` (1); per-quest quality in the SQL table (owner may edit any row).
- `.arpg questchain info <quest>`, `.arpg questchain reward <char> <quest>` (runs the real reward path), GM test, unit tests.

## Interpretation (owner confirmed 2026-12-01: "both interpretations are fine, keep them")
- Zones above 80: their other chain ends still give a Blue; only the longest chain per faction gives the Purple.
- "80+" zone = the zone range starts above 80 (81+); Icecrown / Storm Peaks (80) stay Blue, matching "min level 80 or lower
  gives Blue".
- Numbers from the generator run 2026-12-01: ~1,210 chain ends in 129 zones.
