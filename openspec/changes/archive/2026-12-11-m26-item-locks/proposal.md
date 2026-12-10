# m26-item-locks

## Why
Owner 2026-12-10: protect gear from destructive actions. First idea: ~10 lock slots in the Charm Pouch; preferred
("ideally, if possible"): "some kind of menu or lock toggle with a customizable keybind in a separate add-on instead of the
special slots. This way players have full control." Allowed on a locked item: "imbue, enchant, gems and etc."; blocked:
"destructive options - salvage, disenchant, sell and others you know of".

## Scope
- Lock per item (guid, `item_instance_arpg_lock`), toggled from the new **ArpgLock** addon: key binding (Esc > Key Bindings >
  ArpgLock, no default key), Alt+Right-click in the bags / on the character pane, `/lock`. Padlock on locked slots (default
  bags, Bagnon, character pane), "Locked" tooltip line. Server commands `.lock list | <bag> <slot> [on|off]`.
- Blocked (hook `ArpgHooks::ItemLocked`): sell (vendor), destroy, disenchant, Salvage (companion), and through
  `Item::CanBeTraded`: mail, auction house, trade, guild bank.
- Still allowed: equip / unequip / move, sockets, enchants, exotic enchants, Imbue, Workbench.
- `Arpg.ItemLock.Enabled` (1). Special lock slots in the pouch: not done (owner preferred the toggle).
