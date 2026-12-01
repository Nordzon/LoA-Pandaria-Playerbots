# m11c-workbench-brackets

## Why
Owner 2026-12-01: "Workbenches are looking great! Can you please include a level bracket selector and check if we have skill
gains from this crafting? Basically allow us to craft in different brackets for skill exp, disenchant for mats for higher
level crafting. Does cost in essences increase as we go higher? Because 1 essence per blue in the level 20 bracket seems
low-ish. We should make that at least 5". Answers: "3 catalysts per band for blues, 5 for Epics. Add suggested essence cost
as well."; brackets: "Any bracket".

## Found (before)
- The bench always used the character's own bracket; no skill-ups at all; costs: materials, 1 catalyst (the "1" the owner
  saw), gold - no essences.
- Blanks are disenchantable (the core fills DisenchantID from the client data by quality / item level).

## Scope
- Bracket selector in the window (< Level N >), any bracket 10-90; the bracket's skill gate stays. Above the character's
  level the item can't be worn yet (alts, auction house, disenchanting).
- Skill-ups like a recipe: colour from the bracket's need to the next bracket's need (orange / yellow / green / grey, no gap
  between brackets, green ends at 600 in bracket 90), the server's SkillChance.* and SkillGain.Crafting.
- Catalysts: blue 3 of its band, epic 5 Grand (`Arpg.Workbench.BlueCatalysts/EpicCatalysts`).
- Salvaged Essence per 10 levels of the bracket: green 0, blue 5 (20: 10, 90: 45), epic 15 (60: 90, 90: 135)
  (`Arpg.Workbench.EssenceGreen/Blue/Epic`).
- `.arpg workbench disenchant <item>` (test), GM test 71 extended, unit tests.
