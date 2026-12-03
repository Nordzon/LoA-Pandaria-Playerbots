# m11e-workstations: forges, anvils and fires on the fly

## Why
Owner 2026-12-03: "add to the pet menu the different types of forges ... options to make copper bars and such on the fly.
Perhaps we spawn a forge and remove it after some time of it not being used? Any other class that requires workbenches and
materials - add them as well, I want to freely craft on the fly, no towns or anything else."

## What recipes need (client data, profession spells per SpellFocusObject)
Anvil: Blacksmithing 744, Engineering 201, Jewelcrafting 2. Cooking Fire: Cooking 231. Forge: Mining 31 (all smelting),
JC 1, Engineering 1. Black Anvil 21, Anvil of the Thunder Forges 18, Alchemy Lab 6, Icebellow Anvil 3, Moonwell 2, Black
Forge 2, Altar of Shadows 1, Ghostly Cooking Fire 1. Tools (TotemCategory): Jeweler's Kit 865, Blacksmith Hammer 962,
Virtuoso Inking Set 592, Runed Rod 362 (any rod counts in 5.4.8), Arclight Spanner 229, Gyromatic Micro-Adjustor 92,
Philosopher's Stone 67. The Supplies pages sold only Mining Pick, Blacksmith Hammer, Skinning Knife (under Engineering).

## Scope
- Companion > Professions > "Workstations": the stations your professions use (Cooking Fire for everyone), one by one or
  "Set up all of mine" (a fan in front of you). A station is a summoned spell focus object owned by you; it packs up after
  `Arpg.Stations.IdleSeconds` (300) without a craft that needs it - every such craft resets the timer. Setting up again moves it.
- Companion > Professions > "Profession tools (N missing)": hands out the tools of your professions you do not carry.
- Data: `arpg_station` (name, game object, professions), `arpg_profession_tool`; `.arpg reload` picks them up.
- Debug over SOAP: `.arpg station spawn|info|clear|focus|tools <char>`.
