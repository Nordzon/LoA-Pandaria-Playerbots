## ADDED Requirements

### Requirement: Pandaria quests can be started and handed in
Every real Pandaria quest (not a placeholder, tracking or unavailable quest) SHALL have a quest giver and a hand-in that exist in
the world (spawned creature or object, an item, a spell or a script), as reported by `audit_quests.py`.

#### Scenario: Quest that had no quest giver
- WHEN the audit lists a quest with "no starter in the world" and TrinityCore's data names its quest giver
- THEN after the fix the quest giver offers the quest in game and the audit no longer lists it

### Requirement: Dummy quest spells give their objective credit
When a quest item or clickable object casts a dummy spell listed in `arpg_quest_spell_credit` on its proper target, the caster SHALL get
the row's kill credit (and cast the row's optional follow-up spell). The table is read at start and by `.arpg reload`.

#### Scenario: Klaxxi Tuning Fork on the amber
- WHEN a character on 31004 Preserved in Amber uses the Klaxxi Tuning Fork (spell 121527) on the Ancient Amber Chunk
- THEN the objective "Klaxxi Tuning Fork used on Amber" (credit 62357) is complete

#### Scenario: Spell without a row
- WHEN `.arpg test questcredit` runs a spell with no row
- THEN no credit is given and the reply says there is no row

### Requirement: Opening an NPC counts for its "speak to" objective
When a character opens an NPC's gossip or quest window, the core SHALL give that NPC's "speak to" (TALKTO) quest objective
credit for the quests the character has open, while `Arpg.Quest.TalkOnHello` is 1.

#### Scenario: Speak to Xaril
- WHEN a character with 31216 Dark Skies open talks to Xaril the Poisoned Mind
- THEN "Speak to Xaril the Poisoned Mind" is done

### Requirement: Kills can stand in for a scripted scene
A creature listed in `arpg_quest_kill_credit` SHALL give its `amount` of the listed credit to the killer and to group members
within 100 yards when killed, for those who have the quest open.

#### Scenario: Mantid on foot
- WHEN a character with 31216 Dark Skies open kills a Krik'thik Hiveling
- THEN "Mantid slain" goes up by 5
