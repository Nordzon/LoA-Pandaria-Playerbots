# m23-bag-upgrades - design

## Items (custom, item_template + hotfix_data, pushed at login by HotfixFresh; no client patch)
| Entry | Item | Slots | Charm slots |
| --- | --- | --- | --- |
| 720000 | Charm Pouch (tier 1, existing item, becomes BagFamily 0, 16 slots) | 16 | 8 |
| 720020-720023 | Charm Pouch tiers 2-5 (names "Charm Pouch II".."V") | 22 / 28 / 33 / 36 | 9 / 10 / 11 / 12 |
| 720030-720034 | Essence Bag tiers 1-5 ("Essence Bag" .. "Essence Bag V") | 20 / 24 / 28 / 32 / 36 | 0 |

Container, subclass 0, BagFamily 0, bind on pickup. Pouches are unique (MaxCount 1). Descriptions carry the tooltip text.
Existing pouches grow from 8 to 16 slots on the next load (a bag's size comes from its template).

## Data: `arpg_bag_tier` (world)
`entry` PK, `track` ('pouch' | 'bag'), `tier`, `slots`, `charm_slots`, `cost` (essences to reach this tier: the buy price for
bag tier 1, 0 for pouch tier 1, otherwise the upgrade step). Loaded at startup and `.arpg reload`; a row whose `slots`
differs from `item_template.ContainerSlots` is logged and skipped. The generator writes the items, the hotfix rows, this
table and `ArpgUI/BagTiers.lua` (entry -> charm slots) from one list, so they never disagree.

## Upgrade in place
`Arpg::Bags::Upgrade(player, bag)`: next tier row of the same track; take `cost` Salvaged Essence (700010); `bag->SetEntry`,
`CONTAINER_FIELD_NUM_SLOTS`, state changed, save; then the bag and its contents are re-sent to the client
(`DestroyForPlayer` + `SendUpdateToPlayer`) so bag frames see the new size and name. Works on an equipped bag or one in the
bags. Buying puts Essence Bag tier 1 into a free bag slot, else the bags.

## Charms
`CharmsInPouch` counts only pouch positions `0 .. charm_slots-1` of the equipped pouch (any pouch tier entry). `EnsurePouch`
and `HasItemCount` checks accept any pouch tier, so an upgraded pouch is never granted again.

## Client
ArpgUI `BagSlots.lua`: post-hook Bagnon `ItemSlot:Update` and Blizzard `ContainerFrame_Update`; when the slot's bag holds a
pouch tier and the slot index <= charm slots, show a gold overlay (own texture, so quality borders stay). Install with
`install-addons.ps1`.
