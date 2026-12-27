# m62-filter-copy
Owner 2026-12-27: "add an option for the loot add-on to copy settings from other characters".

- Loot filter window: "Copy from..." lists the characters of the same account that have saved rules (rules on / total). A name box takes any
  other character, because the owner's characters are spread over three unlinked accounts; mates can share a filter the same way.
- Copying replaces all rules of the current character (order and ticks included), after a question. The other character is not changed.
- Server: `.lootfilter sources` / `.lootfilter copy <name>` (tests: `.arpg filter sources|copy`). Companion on/off is not copied.
