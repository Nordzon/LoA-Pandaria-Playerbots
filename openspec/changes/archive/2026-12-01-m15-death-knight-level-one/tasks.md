# Tasks: m15-death-knight-level-one

- [x] 1.1 SQL: playercreateinfo class 6 -> Deathknell (Horde), Coldridge Valley (Alliance), Wandering Isle (Pandaren)
- [x] 1.2 SQL: arpg_dk_spell_level (generator from DBC: kit 1-8, specs 10, stretched 12-78, 80+ kept) + arpg_dk_quest_skip
- [x] 1.3 write-confs: StartHeroicPlayerLevel 1, MinLevelForHeroicCharacter 0, HeroicCharactersPerRealm 10
- [x] 1.4 Core: not needed (the level map lives in the generator + SQL; runtime only applies the table)
- [x] 1.5 Character/DeathKnight: spell levels into SpellInfo (startup / reload), plate ReqLevel 40, quest skip (login + quest
      reward), starting outfit -> the race's Warrior outfit (OnCreate); upstream: Player::ArpgMarkQuestRewarded (tiny)
- [x] 1.6 Client patch: SpellLevels.dbc (new levels), CharStartOutfit.dbc (DK rows = Warrior rows); ArpgUI talent tiers 15/30/45
- [x] 1.7 Commands `.arpg dk info <char>`; GM test 75 (headless DK per faction: level 1, zone, spells, skip, plate at 40)
- [x] 1.8 Docs; full run; commit + push; archive
