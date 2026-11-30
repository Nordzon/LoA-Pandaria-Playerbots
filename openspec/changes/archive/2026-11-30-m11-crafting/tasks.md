# Tasks: m11-crafting (owner 2026-11-30; commit after each step)

## 1. Catalysts only where you choose
- [x] 1.1 Arpg.Catalyst.AutoUse (default 0): Crafting::UseCatalyst only when on; GM test 28 adjusted

## 2. Workbench (server)
- [x] 2.1 Core/Workbench: bracket -> skill gate, cost multipliers (green 1x, blue 3x, epic 8x..15x), unit tests
- [x] 2.2 gen_workbench.py: per profession the slots / types it makes (from its recipes' created items) and per bracket the
      materials (the bracket's trade goods its recipes use) -> arpg_workbench, arpg_workbench_mat
- [x] 2.3 Loot/Workbench: ".workbench data <skill>" (hidden ARPGW lines), ".workbench craft <skill> <option> <quality>":
      checks skill / materials / catalyst / gold, takes them, gives the blank (max affixes), test events
- [x] 2.4 Companion menu entry opens the window (hidden line "ARPGW|open|<skill>")
- [x] 2.5 GM test 71-workbench (data, refused without mats, craft green, blue needs a catalyst, epic only from 60)

## 3. Workbench window (ArpgUI)  [ALL OK 17:49]
- [x] 3.1 Workbench.lua: TradeSkill-like frame: option list (slot/type), quality tabs, cost list with have/need, Craft

## 4. Enchanting Imbue (server)  [written + compiles; full run 17:55 pending]
- [x] 4.1 Affix line operations on a stored item roll: reroll line, raise line tier (cap), add chosen affix (free slot)
- [x] 4.2 ".imbue data" (items with lines), ".imbue reroll|raise|add ..." with skill gates and costs
- [x] 4.3 GM test 72-imbue (test knob Arpg.Test.ForceAffixCount for a known free line; GM add takes "first")

## 5. Imbue window (ArpgUI)
- [x] 5.1 Imbue.lua: item list, the item's lines, three actions with costs, add-affix picker (/imbue; companion Enchanting > Imbue)

## 6. Docs, archive
- [x] 6.1 SPEC, CODEMAP, OWNER-CHECKS, PROGRESS; archived 2026-11-30
