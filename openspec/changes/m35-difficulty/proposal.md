# m35-difficulty: each player picks their own difficulty

## Why
Owner 2026-12-16: let each player tune the open world: monsters up to 5 levels above them while levelling, a chosen
monster tier at 90 that grows with Paragon, and fewer but beefier Champions ("less mob kills and more 1v1"). The core pays
at most +20% XP for higher monsters, so harder play must get its own XP rule. Numbers: `docs/BALANCE.md` §17.

## What
- Per character (`character_arpg_difficulty`): **difficulty** 0-5 (levels added to the monsters near them), **Champions**
  normal / fewer / duel, **tier** 0-10 at 90 (unlocked one per 5 Paragon levels). ArpgUI panel (minimap "D" button, `/difficulty`; owner 2026-12-16: not on the companion), player
  `.difficulty`, GM `.arpg difficulty <char> ...`.
- Monster level near players: the **average** level of the real players near it (was: highest) + the average difficulty,
  never more than `Arpg.Difficulty.MaxAbove` (5) above that level; still upward only, zone cap, server cap 90.
- Champions and Superuniques: band offset + difficulty, capped at +5.
- XP (difficulty > 0, monster above the player): the core's level bonus is replaced by the monster's health ratio
  (base health at its level / at the player's level), then x (1 + 5% x difficulty).
- Tier at 90 (every open-world zone, all monsters incl. Champions / Superuniques): health +25%, damage +15%, XP and
  Paragon XP +30%, magic find +10% per tier; average of the real players near. The Vale's Paragon world tier stays and
  stacks.
- Champions: normal (camps every 100 yd, band minions, 1 item), fewer (141 yd, 1-2 minions, health x1.67, damage x1.17,
  XP x1.75, 1-2 items), duel (200 yd, no minions, health x3, damage x1.33, +1 affix, XP x3, 2 items). Most 2 items
  (owner). Camp mode = average of the real players near.
- Everything in `arpg.conf` (`Arpg.Difficulty.*`), `.arpg reload` picks it up. Difficulty 0 / normal / tier 0 = today
  (apart from average instead of highest level with friends).

## Out of scope
Dungeons and raids (own scaling), loot item level (stays the player's level), bots' own settings (bots never count).
