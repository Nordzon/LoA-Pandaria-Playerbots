# m21-hearthstone: Hearthstone cooldown 2 minutes (first 1 minute)

## Why
Owner 2026-12-05: "change the Hearthstone cooldown to 1 minute" (stock 30 min; single-player ARPG, travel should not gate play).

## Scope
`Character/Hearthstone.cpp`: PlayerScript OnSpellCast for 8690 -> 0.5 s later the spell + category cooldown is replaced by
`Arpg.Hearthstone.CooldownSec` (120; owner 2026-12-05 23:28 "make it 2 mins", was 60) and sent to the client. Other hearth items unchanged. Test: 80-hearthstone.gmtest.
