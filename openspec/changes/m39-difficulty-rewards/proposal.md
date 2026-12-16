# m39-difficulty-rewards: difficulty pays in loot and gold; a separate dungeon slider

## Why
Owner 2026-12-17: "can we have the difficulty sliders also grant increased chance of magic items and gold? ... Same deal for
champs on mid and high difficulty." (numbers proposed and accepted: "I like the suggestions"), then "apply a similar
difficulty option for dungeons that will apply in Solo mode as well" with "Rifts separate and make the slider separate".

## Scope
- Per difficulty level d (open world: the personal slider; inside a 5-man dungeon: the dungeon's fixed difficulty):
  +10% magic find, +10% gold find, +1% chance of one more magic item per ordinary kill (green/blue from the Champion table),
  Champion / Superunique items +2 quality points from green to blue, Unique chance x(1 + 10%). At +5: +50/+50/5%/10 pts/x1.5.
- Champion modes on Champion kills only: fewer +25% MF / +25% gold / +5 pts / Unique x1.25; duel +50/+50/+10/x1.5.
- Dungeon slider (`character_arpg_difficulty.dungeon`, 0-5, separate from the open-world one): every 5-man dungeon (solo,
  group, Dungeon Finder; not rifts, not raids). Monster level = chosen level + d, at most `Arpg.Difficulty.MaxAbove` over the
  players. Fixed when the instance first counts its players (a group: average of the real players). Bosses: +10% per level
  chance of one extra blue item; their Unique ladder starts +5 points per level (20% -> 45% at +5).
- Dungeon level row (owner 2026-12-17 "add the level selector"): the m5 level selector had no in-game button; the panel row sets
  one level for every dungeon (`character_arpg_dungeon_level` map 0; a per-dungeon choice still wins). AutoBalance fix: a level
  raised by the slider rescales even inside AutoBalance's skip range (on-level dungeons were left unscaled).
- Commands `.difficulty dungeon N`, `.difficulty dungeonlevel N`, `.arpg difficulty <char> dungeon N`, `.arpg dungeon reset <char>` (tests);
  the ARPGY data line gets fields 13-21; ArpgUI panel gets a "Dungeons" row and the reward text.
- All numbers in `arpg.conf` (`Arpg.Difficulty.Reward*`, `ChampionModeRewards`, `Dungeon*`).

Out of scope: rift rewards (own ladder), raid difficulty.
