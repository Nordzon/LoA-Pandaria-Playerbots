# m75-no-profession-tools
Why: Blacksmithing recipes want a Blacksmith Hammer in the bags. Owner 2026-12-30: remove it, then "remove the other tool requirements as well".

Scope: the 2962 recipes of Blacksmithing, Alchemy, Engineering, Enchanting, Jewelcrafting and Inscription that need a tool (hammer, Philosopher's
Stone, spanner, rods, Jeweler's Kit, inking set, ...). Only the client asks for tools (the server never checks TotemCategory), so this is a client
patch change: SpellTotems.dbc, professions listed in `Arpg.Profession.NoToolSkills`. No server restart.

Not in scope: anvil, forge and other workstations; the companion still hands out tools (harmless).
