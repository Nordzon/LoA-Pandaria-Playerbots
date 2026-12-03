# q3-vehicle-quests: quests whose vehicle nobody hands out

## Why
Owner 2026-12-03, after 26058 Krom'gar guns: "check for other quests with similar issues ... where we need to mount static
defense-like structures and such ... attempt a similar fix. Proceed on your own as much as possible."

## Survey (how the candidates were found)
- Client spells that seat a player (aura 236 CONTROL_VEHICLE, 771) or summon a player-driven vehicle (SummonProperties
  control 4), that nothing on our server casts: no `npc_spellclick_spells`, SmartAI cast, `spell_linked_spell`, trigger from
  another spell, quest source spell, item spell, condition or C++ reference.
- Matched to spawned vehicles and quest texts ("use the cannon", "board", "mount") in the Horde 20-50 zones (the owner's path).
- TCPP diff of `npc_spellclick_spells` (174 entries we lack): mostly script-driven seats with npcflag 0 there too.
- Each hit checked by hand: quest giver gossip / SmartAI, vehicle seat (can the rider steer?), action-bar spells, targets,
  phases, kill credit.

## Fixed (database only, `2026_12_03_02_arpg_vehicle_quests.sql`)
| Quest | Was | Now |
| --- | --- | --- |
| 26082 To Battlescar! (Stonetalon, Horde) | nothing cast 78374 Summon Krom'gar Demolisher; empty action bar | accepting seats you in a Demolisher (Hurl Boulder, Ram); Grebo gives another |
| 26649 Drive-By Piracy (Cape of STV) | Oarsman gossip had no option; no spell position for 81537 | Oarsman gives a boat you steer, "Fire!" cannon |
| 26697 The Final Voyage of the Brashtide (Cape of STV) | no wind rider; handbomb dummies did nothing; fleet in an unreachable phase | Kebok gives a Bold Wind Rider you fly; handbombs kill and credit; fleet visible |

## Checked, left alone
- 26703 Bloodsail's End: upstream stopgap works (Kebok teleports you to the Riptide; aggroing Firallon credits).
- Scripted already: Thousand Needles river boats (Griznak / Mazzer), Silverpine Horde Cannon, Azshara mortars and shredder,
  Ashenvale Astranaar Thrower, Ol' Blasty, Blam Turret, Brotherhood Flying Machine, Lord Azrethoc.
- Alliance-only or 80+ (not on the owner's path): Big Papa / Large Daddy / Blue Steel (Stonetalon Alliance), Twilight
  Highlands turrets, Northrend harpoons. Candidates stay listed in the session notes if the owner goes there.

## Scope
Database only, one idempotent SQL file. No C++. Live after a world restart.

## Second sweep (owner: "look at them" - Alliance-only and 80+)
Detector that matches the Krom'gar symptom exactly: spawned creatures whose vehicle has an enterable seat (the core then
shows the click cursor) but no `npc_spellclick_spells` row (clicking does nothing). 300+ hits, mostly NPC-only seats; checked
against quests, TCPP and the spell data. Fixed in `2026_12_03_03_arpg_vehicle_quests_2.sql`:

| What | Fix |
| --- | --- |
| TCPP click rows we lacked (quest-gated or player turrets): Horde Siege Tank 11652, Storm Totem 11895, Frostbite 12910, Brann's Flying Machine 12973, Onslaught Warhorse, Grit, Aronus 25316, Deepholm Wyvern 27123, Children's Week rides, Stonebull Crayfish 29349, Rocket Defense Turret, Clean Cannon X-2, Air Defense Cannons, Krazz Cannon, Skyshredder Turret (28591), Ghostwing, Safirdrang | rows + conditions copied from TCPP |
| 24939 Run Out the Guns (Southern Barrens, A) | Shore Battery click + "Fire!" cannon (its own impact is a ground dummy that never hits the unselectable rowboats) |
| 26708 AHHHHHHHHHHHH! (Redridge, A) | Siege Tank click, Stormwind faction, Machine Gun + Ram; invaders respawn 20 s |
| 26074 Beginning of the End, 26077 Final Delivery (Stonetalon, H) | balloon rides: gossip credit + real flight paths 2141 / 2120 (gen_quest_rides.py) |
| 25120 Marley's Final Flight (S. Barrens, A), 25652 Commandeer That Balloon! (Stonetalon, A) | gossip credit + teleport to the hand-in |

Not fixed (need a scripted scenario, not a vehicle): 26362 / 26775 Be Raptor (Zul'Gurub vision, credits from 4 NPCs nothing
gives), Twilight Highlands Horde-intro zeppelins (event script), 13993 You're the Bomb! (no quest giver at all).
Fine as they are: 27222 Take Down Tethyr! (no objectives: completes on accept), 27740 Baba Bogbrew, 14479 (travel, no objective),
Thousand Needles boats, Paint it Red! (accept script), Northrend harpoons with clicks.
