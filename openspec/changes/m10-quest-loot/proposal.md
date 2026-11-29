# m10-quest-loot

## Why
Owner 2026-11-29: "Can we make the quests drop a level-appropriate RNG loot? ... Today the quest loot is underwhelming" and
"when grabbing Epic loot ... I will get item that my toon cannot wear (with blank bases). Can we have down-scaled Epics/Blues
for lower levels?" Decisions: "keep the slot and base, roll our affixes and scale to player level, 10% as you recommend".

## Scope
- Quest gear rewards become their blank (same slot, item type, quality, main stat) at the player's level on arrival in the
  bags; the quest window is unchanged. `Arpg.Quest.BlankRewards`.
- Down-scaled blues/epics: blank bases for every slot/type/bracket that has no real blue/epic (copy of the best lower
  quality there, stats x1.2 per quality step); Strength mail variants up to level 40. New ids appended (existing stay).
- Spec pass falls back to the blank when no real item of the type/stat exists at the loot level; the 10% "as dropped" share
  keeps only the class's armour type.
