# m64-hidden-loot

**Why (owner 2026-12-27):** a corpse kept the loot cursor but opened empty. First cause (fixed the same day): the companion took a
drop whose condition the player does not meet. A second cause was found while looking for similar drops: the core hides some drops
without a condition (a recipe of another profession or already known, the other faction's item, a quest starter already used) but
still counts them, so without the companion the corpse stays lootable for ever, and with it the player gets items meant to be hidden.
About 650 items on 2,000 creatures. Owner: "yeah, go for it".

**What:** one check, "does anybody who may loot this corpse still see something?" (`ArpgHooks::NothingLeftToLoot`):
opening or closing such a corpse closes it for good; the companion takes only what the loot window shows.
Groups: open while any member sees something, a roll runs or a member is offline. Gold always counts.

**Not in scope:** chests and other objects, skinning, pickpocketing, raid personal loot.
