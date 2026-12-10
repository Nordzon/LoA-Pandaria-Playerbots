# Tasks - m24-exotic-crafting

## A. Proc engine + affix rescale
- [x] A1. `Core`: rank table math (chance window, damage window +-10%, DoT half), damage total per effect, global cooldown check; unit tests
- [x] A2. `arpg_proc_rank` SQL + loader; `Arpg.Proc.GlobalCooldownMs`
- [x] A3. `AffixEffects.cpp`: power-based damage, random roll order + global cooldown, crushing blow / heal procs on it
- [x] A3b. Heal procs: 30-90% scale, power-based damage, HoT ticks at half chance, global cooldown (old per-effect cooldown removed)
- [x] A4. DoT-tick procs `dot_proc_nova|chain|spread` (effects, affixes, tuning rows)
- [x] A5. Affix tiers of proc affixes -> new scale (generator), `value2` column + damage roll at loot, migration of existing items
- [x] A6. Client patch: effect texts for dot_proc_* (+ ally_atonement placeholder) appended to EFFECTS; new affix names 88-90 (suffix rows); rebuild MPQ
- [x] A6b. ArpgUI: proc damage % on owned items (server line, same path as gem / enchant numbers)
- [x] A7. GM tests: new 87-exotic-procs (cooldown, DoT procs, migration via `.arpg test procline`); 23 + 66 set GlobalCooldownMs 0 -: chance window, cooldown blocks a second proc within 1 s, AP vs SP pick, DoT proc

## B. Gems (Jewelcrafting)
- [x] B1. Gem items (custom, prismatic, Unique-Equipped per effect) + hotfix rows + client patch GemProperties / enchant text
- [x] B2. `item_instance_arpg_gem`, roll at craft; `ArpgHooks::GemSocketed` upstream touch -> `item_instance_arpg_socket`; totals read sockets
- [x] B3. Workbench JC options + costs; ArpgUI recipe list + tooltip numbers
- [x] B4. GM test: craft gem rank N -> chance/damage in window, socket -> effect active, second same-effect gem refused

## C. Enchants (Enchanting)
- [x] C1. `item_instance_arpg_enchant`, Workbench "Exotic enchant" option with item picker, slot-0 display id
- [x] C2. Slot rules (weapon / off-hand+shield / gloves+bracers), totals read enchants
- [x] C3. GM test: enchant -> effect active (procinfo), wrong slot refused (88); replacing an enchant not scripted - in OWNER-CHECKS BT

## D. Finish
- [x] D1. SPEC + CODEMAP + OWNER-CHECKS (install MPQ, craft + socket, feel of procs); full run green, commit + push
- [ ] D2. Owner check; merge deltas, archive

## E. Owner follow-up (2026-12-10 22:40)
- [x] E1. Imbue window wider (860), each line spells out what it does (+ proc damage), add-list shows each option's effect:
      server sends a code per line/option (`AffixLineCode`, same encoding as the loot tooltip); GM 72 checks the fields
- [x] E2. Build + restart (owner online - waits for his OK), run 72-imbue alone, copy ArpgUI to the client, commit + push
