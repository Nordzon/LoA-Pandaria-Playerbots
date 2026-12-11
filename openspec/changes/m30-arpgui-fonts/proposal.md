# m30-arpgui-fonts

## Why
Owner 2026-12-12: "increase the font size ... I want to read the quests", without touching UI Scale. MoveAnything (installed
by the owner) moves and scales whole windows but has no font setting.

## Scope
ArpgUI `Fonts.lua`: `/fonts quest <70-200>` (quest log, quest dialogs, gossip, books, mail) and `/fonts ui <70-200>` (general
game fonts, tooltips, tracker), percent of the game's own size, saved account-wide, applied at login; `/fonts reset`.
