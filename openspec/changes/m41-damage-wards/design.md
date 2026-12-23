# m41-damage-wards design
- Two effects appended to `Core::Effect` (51 `phys_dr_pct`, 52 `magic_dr_pct`: the client patch's row ids use these numbers).
- Four affix rows (91-94): shield and jewellery have their own ranges, same names and effects.
- Shields share the off-hand slot group with books and orbs, so the pool gets an extra SHIELD bit (8192). Only the roller's mask
  check sees it; `AffixSlotGroup` (exotic enchants, Workbench) is unchanged.
- `Loot/DamageWards.cpp`: own UnitScript, installed after Champions (the Arcane Caster hook overwrites the damage).
- Champion affix hits (`AffixHit`) skip the hooks: `AfterWards` by their school. Ground skills: `WardMult` in `TakenMult`, as
  physical, the rule m19b set for "damage taken" effects.
- Total cap 50% per kind in `EffectTotals::Get` (a guard; gear reaches 25%).
- Multiplies with armour, tank passives, Shield Guard and `dr_vs_elite_pct`.
