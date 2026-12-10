# m26-item-locks tasks
- [x] 1. Core hook `ArpgHooks::ItemLocked` (def Item.cpp): Item::CanBeTraded, destroy + sell (ItemHandler), disenchant (Spell.cpp)
- [x] 2. mod_arpg `Loot/ItemLocks` (table, cache, orphan cleanup at startup), Salvage skips locked items, `Arpg.ItemLock.Enabled`
- [x] 3. Commands `.lock` (player) / `.arpg lock <char> ...` (tests); `.arpg test disenchant` reports locked as not allowed
- [x] 4. ArpgLock addon: binding, Alt+Right-click, /lock, padlocks (default bags, Bagnon, character pane), tooltip line
- [x] 5. GM 90-item-locks
- [x] 6. Build + restart (owner OK), GM 90 alone; install addon; full run; commit + push; SPEC / CODEMAP / OWNER-CHECKS
- [x] 7. (owner 2026-12-11: sell, disenchant, mail, auction refused - "close the change") Owner check in game (lock/unlock, sell/destroy/salvage/disenchant refused, mail/AH/trade refused); merge delta, archive
