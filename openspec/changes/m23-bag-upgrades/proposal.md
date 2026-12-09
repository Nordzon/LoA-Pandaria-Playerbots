# m23-bag-upgrades

## Why
Owner 2026-12-09: with so many gathering professions, four bags feel limiting even with 999 stacks, and the Charm Pouch takes
one bag slot for charms only. "I REALLY love the charms": the pouch should become a real bag with charm slots, and both the
pouch and the normal bags get an upgrade track paid in Salvaged Essence.

## Scope
- **Mixed Charm Pouch.** The pouch becomes a normal bag (anything fits). Only its first N slots are **charm slots**: a charm
  counts only there; charms anywhere else (normal pouch slots, other bags) are inert. Charms may be looted into any slot
  (owner: no slot refusal).
- **Pouch upgrade track** (one item per tier; upgrading keeps the contents):

  | Tier | Charm + normal | Step cost (essences) |
  | --- | --- | --- |
  | 1 | 8 + 8 = 16 | granted |
  | 2 | 9 + 13 = 22 | 60 |
  | 3 | 10 + 18 = 28 | 150 |
  | 4 | 11 + 22 = 33 | 350 |
  | 5 | 12 + 24 = 36 | 750 |

- **Essence Bags** for the other bag slots, bought and upgraded at the companion:

  | Tier | Slots | Step cost |
  | --- | --- | --- |
  | 1 | 20 | 25 (buy) |
  | 2 | 24 | 50 |
  | 3 | 28 | 100 |
  | 4 | 32 | 200 |
  | 5 | 36 | 400 |

- Each character pays for its own; no level requirement (owner).
- **Clarity:** charm slots get a gold overlay in Bagnon and the default bags (ArpgUI); charms and pouches get a tooltip line
  (item description) saying where charms count and how many charm slots the pouch has.
- Companion menu "Bags": buy an Essence Bag, upgrade the pouch, upgrade each Essence Bag. GM command `.arpg bag`.
- Numbers live in `arpg_bag_tier` (SQL, `.arpg reload`), generated with the items by `sql/tools/gen_bag_tiers.py`.

## Out of scope
- More than 36 slots in one bag: the 5.4.8 client and the server cap a container at 36 (`MAX_BAG_SIZE`).
- Account-wide upgrades, level gates, bank bags.

## Risks
- Upgrading changes a live bag's entry and size: the client must be told (the bag object is re-sent). To check in game.
- Ore and herbs can fill the charm slots (no refusal, owner's choice); the gold overlay makes this visible.
