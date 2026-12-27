# m66-charge-cooldowns

**Why (owner 2026-12-28):** "I have a few items with -ability cooldowns on me and the tooltip for Hand of Gul'Dan shows me every 15
seconds. Is that intended?" -> "yeah, get that fixed - cooldown tooltips and recharge speed for skills". The affix only cut ordinary
cooldowns; charges recharge on their own timer (`SpellHistory`), and the client's tooltips know only the stock numbers.

**What:**
1. `ArpgHooks::ChargeRegen`: "-X% ability cooldowns" (cap 30%) shortens the recharge of every spell with charges; the client gets the
   real time (SMSG_SEND_SPELL_CHARGES) after the cast and when the next charge starts.
2. ArpgUI `Cooldowns.lua`: spell tooltips show the shortened cooldown / recharge in green (`.cooldown data`).
3. Rides along (owner report 2026-12-27, Kayra Longmane): a player's pet / guardian / companion cannot attack a creature its owner is
   on good terms with (`Unit::Attack`).
