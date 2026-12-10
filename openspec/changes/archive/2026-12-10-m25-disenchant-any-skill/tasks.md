# m25-disenchant-any-skill tasks
- [x] 1. Spell.cpp CheckItems: below the requirement ask GatherUnderskilled (SKILL_ENCHANTING, Arpg.Disenchant.AnySkill)
- [x] 2. ArpgHooks::DisenchantLootId (Player::SendLoot) + mod_arpg Gathering: best row the skill allows
- [x] 3. CraftSkillRange: Disenchant (13262) always orange (Arpg.Disenchant.AlwaysSkillUp)
- [x] 4. Config keys (M9Settings, KnownKey, arpg.conf.dist); `.arpg test disenchant <char> <itemId>`; GM 89
- [x] 5. Build + restart (owner OK), GM 89 alone, then commit + push; SPEC / CODEMAP / OWNER-CHECKS
- [x] 6. Owner check (2026-12-10: "gucci") in game (disenchant a high item at low skill, mats, skill-ups); merge delta, archive
