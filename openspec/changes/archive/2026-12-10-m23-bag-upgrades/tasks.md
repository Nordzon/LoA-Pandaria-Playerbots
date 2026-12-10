- [x] 1. Generator `sql/tools/gen_bag_tiers.py`: items 720000 (update) / 720020-23 / 720030-34, hotfix_data, `arpg_bag_tier`,
      charm descriptions, `ArpgUI/BagTiers.lua`. Run it -> `sql/world/2026_12_09_09_arpg_bag_tiers.sql`.
- [x] 2. In `Charms/Charms.{h,cpp}` (a new .cpp needs a CMake re-configure): load tiers, Describe, Buy, Upgrade in place (essences, entry, size, re-send to client).
- [x] 3. Charms: count only the pouch's charm slots; any pouch tier counts as "has a pouch"; fresh charms move into a free
      charm slot at the next scan (`PlacePending`); 58-charms updated.
- [x] 4. Companion menu "Bags"; GM command `.arpg charm bags <char> info|buy|upgrade <slot|pouch|essence>|put <guid|last> <pos>|essences <n>`.
- [x] 5. ArpgUI `BagSlots.lua` (Bagnon + default bags overlay), toc, install.
- [x] 6. GM test `86-bags.gmtest`; spec delta; SPEC 4.4; CODEMAP.
- [x] 7. Full run green, commit + push; OWNER-CHECKS (upgrade in game, Bagnon colours, tooltip lines).
- [x] 8. Owner check, archive. (owner 2026-12-10: bags, upgrades, charm slots all fine; Bagnon needs a close+open after an upgrade)
