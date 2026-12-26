# m52-unique-batch: 20 more Uniques (approved 2026-12-26, with the class fix for all 26)

**Why:** only six gear Uniques exist (owner 2026-12-26: "Do we really only have 6?"). Asked for 20: as many armour slots as
possible and 10 weapon types. Numbers = level 85-90 (T5); lower tiers follow BALANCE 8b.

| # | Name | Type / slot | Power |
| --- | --- | --- | --- |
| 1 | Nightwhisper | dagger | every 5th hit: shadow bolt 210-260% Power |
| 2 | Windfang | fist weapon | 10% on hit: two more strikes at half damage |
| 3 | Oathkeeper's Answer | one-handed sword | 25-30% when struck: holy burst, 8 yd |
| 4 | Dawnbringer's Gavel | one-handed mace | 25-30% on heal: jumps to 2 hurt allies for 40% |
| 5 | Gravedigger | two-handed axe | killed monsters explode for 10% of their health |
| 6 | Winter's Verdict | two-handed sword | 25-30% on hit: frost burst + 50% slow |
| 7 | Serpentcoil Glaive | polearm | every 5th hit: nature damage around the target |
| 8 | Emberfall Spire | staff | on cast (owner 2026-12-26): 25% per damaging spell cast: meteor with our red circle |
| 9 | Galestring | bow | every 5th shot also hits 4 enemies near the target |
| 10 | Soulward Wand | wand | on cast (owner 2026-12-26): 15% per spell cast: shield 11-13% of health |
| 11 | Crown of the Second Mind | head | each kill: cooldowns -2 s |
| 12 | Locket of the Last Breath | neck | killing blow leaves 1 health + 25% shield, once per 5 min |
| 13 | Cloak of the Near Miss | back | leave a red zone before it lands: +15% damage 6 s |
| 14 | Emberscale Raiment | chest | 25-30% when struck: fire burst |
| 15 | Bindings of the Red Thorn | wrists | every 5th hit: heavy bleed |
| 16 | Grips of the Pack Lord | hands | pets / demons +25% damage |
| 17 | Brewer's Girdle | waist | potions also shield 20% of health |
| 18 | Legguards of the Long Hunt | legs | each kill +3% damage 15 s, max 5 |
| 19 | Wall of the Black Ox | shield | 25-30% on block: shockwave in front |
| 20 | Band of Stolen Time | ring (trinkets carry no affixes) | 10% on hit: 20% haste 6 s, at most every 20 s |

**On cast:** new trigger: rolls once per finished spell cast (any number of targets, no DoT ticks, no wand shots).
Today's 'on hit' rolls on every direct spell or melee hit.

**Known gaps:** `arpg_unique` has no weapon subclass; "when struck" only does absorbs today (AffixEffects.cpp); whether trinkets
can carry our affixes is unchecked. Needs a client patch + updater publish. Balance watch: 2, 5, 16, 18. Test in two groups of 10.
