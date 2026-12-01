# m15-death-knight-level-one

## Why
Owner 2026-12-01: "I want Death knights to be similar to other classes where you start from level 1. We can have them start
where undead start and follow that quest line for horde. For alliance it will be Dun Morogh. Remove the class-tied quests
from their chains and keep the non-class ones with continuity. Spread skills across levels to approximate other classes and
match with available talent points. Show me the plan so I can approve/amend before we go into implementation."

## Found
- Start: every race's DK row in `playercreateinfo` is Acherus (map 609) at level 55 (`StartHeroicPlayerLevel` 55);
  creating one needs a level-55 character (`CharacterCreating.MinLevelForHeroicCharacter`), 1 per realm.
- Spells: learned when the level reaches the spell's level (SpellLevels.dbc, `Player::LearnSkillRewardedSpells`); the DK kit
  sits at 55-87 (14 spells at 55-56). Spec spells (SpecializationSpells.dbc) at 55-87.
- Talents: the server already gives a tier every 15 levels to every class (`CalculateTalentsPoints`); only the client's
  talent window shows DK tiers at 56/57/58.
- Start gear: the level-55 Acherus outfit (CharStartOutfit.dbc, server + client).
- Starting zones gate their chains behind class quests (Deathknell: 26801 -> "Simple Scroll" / class step -> 28651); new
  pairs already borrow the Warrior's (m6 `arpg_quest_proxy`).

## Plan
1. Creation: `StartHeroicPlayerLevel` 1, no level-55 requirement, no 1-per-realm limit (write-confs).
2. Start location: Horde races -> Deathknell (the Undead start), Alliance races -> Coldridge Valley (Dun Morogh); `playercreateinfo`
   rows for class 6 (SQL). Pandaren: see question 1.
3. Quests: for a DK the class-tied steps of those chains are skipped - when the quest before a class step is turned in, the
   class steps are marked done (no rewards), so the next non-class quest is offered as for any class. Generator finds the
   class steps per start zone (like gen_start_quests.py); Acherus' own chain is never offered.
4. Spells: new levels for the DK kit, spec spells and runes (table in design.md): the 55 kit spread over 1-8, specialization
   at 10 like every class, the rest stretched over 12-78 keeping their order, mastery 80 / 81-87 unchanged. Server: SpellInfo
   levels rewritten at startup (like AnyWeaponSkills); client: SpellLevels.dbc in our client patch (spellbook shows the right
   levels). Settings / data in SQL (`arpg_dk_spell_level`), editable.
5. Talents: tiers 15/30/45/60/75/90 (server already); ArpgUI fixes the client's talent window for DKs.
6. Start gear: a level-1 set instead of the Acherus outfit (server at creation + client preview row).
7. Armour: mail until 40, plate from 40 like Warriors / Paladins (see question 3).
8. Runeforging + Death Gate at 20 (Death Gate takes you to Acherus' runeforges, and back).
9. Tests: create a DK headless (test-char-create.ps1) per faction: level 1, start zone, spells at 1, none of the 55 kit;
   level to 10/20 -> spec spells / Death Gate; quest chain skip; unit test for the level map.

## Questions
1. Pandaren DKs: Wandering Isle like other Pandaren (its class steps skipped the same way), or Deathknell / Coldridge?
2. Is the spell table OK (design.md)? E.g. Bone Shield stays at 78, Death Strike moves to 12, Mind Freeze to 18.
3. Plate from 40 like Warriors, or plate from level 1?
4. Existing DK characters (bots, if any of yours): unchanged except they may learn spells that moved below their level.

## Owner answers (2026-12-01)
1. Pandaren DKs start on the Wandering Isle. 2. Spell table as suggested. 3. Mail until 40, plate from 40. 4. No DKs exist.

## Findings while planning the quests
- Coldridge Valley: the class steps (3106 ... / 24531 ...) are a side branch; nothing after them needs them -> nothing to do.
- Wandering Isle: "Much to Learn" / "The Lesson of the Iron Staff" have class-free versions (29404 / 29405) -> nothing to do.
- Deathknell: "Novice Elreth" (28651, given by the class trainers) needs one class quest -> for a DK the Warrior's two
  steps (3095 Simple Scroll, 24969 Charging into Battle) are marked done without rewards once "Scourge on our Perimeter"
  (26801) is turned in, and 28651 goes straight into the quest log (`arpg_dk_quest_skip`).
- Plate: the DK's SkillRaceClassInfo row for Plate Mail (906) has ReqLevel 0 (Warrior/Paladin 40) -> set to 40 at startup.
