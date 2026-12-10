# m25-disenchant-any-skill

## Why
Owner 2026-12-10: "allow disenchanting any level item and grant skills at any point. Give the skill appropriate enchanting
mats. I now want to start doing it and since all items scale, I have nothing to disenchant." Items drop at the character's
level, so a fresh enchanter on a high character only finds items far above their skill and cannot level Enchanting.

## Scope
- Disenchant any item at any Enchanting skill (`Arpg.Disenchant.AnySkill`, reuses `ArpgHooks::GatherUnderskilled` in
  `Spell::CheckItems`). You still need the Enchanting profession.
- Below the item's requirement the loot is the best ItemDisenchantLoot row your skill allows (same item class, the item's
  quality, else lower down to green) - new hook `ArpgHooks::DisenchantLootId` in `Player::SendLoot`.
- Every disenchant gives the crafting skill-up (`Arpg.Disenchant.AlwaysSkillUp`: Disenchant is always orange via
  `CraftSkillRange`; points = `SkillGain.Crafting`), up to the trained cap.
- Out: client changes (the MoP client does not check the disenchant skill), group disenchant rolls.
