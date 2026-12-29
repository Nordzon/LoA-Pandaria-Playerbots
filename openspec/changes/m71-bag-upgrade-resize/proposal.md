# m71-bag-upgrade-resize
Why (owner 2026-12-29): the Horn of Banthar vanished after looting. Ranira's Essence Bags went from 32 to 36 slots in that session; the
client kept the old size, so 9 items in slots 33-36 were invisible (and the quest log counted 0/1) until a relog.

Scope
- An upgrade makes a new bag item, moves the contents slot by slot and destroys the old bag, so the client sees a bag it does not
  know yet. The item lock goes along.
- Chat line after an upgrade: relog once if the new slots do not show.
Not in scope: bag prices and sizes.
