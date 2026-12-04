# m17-vows: selectable play-style powers with a price

## Why
Owner 2026-12-03, on a shield-and-mace Discipline Priest weaving auto-attacks ("battle priest"): "I want it to COST
something to the player in case they want to go that route, think some kind of malus - perhaps lower spell and healing
power. And make it some kind of selectable power. Ideally we can think of other such for melee and ranged dps and tanks so
there's extra flavour to be had (at a cost)." Follow-up: "make this more spicy and allow ANY class to pick ANY VOW. Please
invent some others that will do things with game mechanics, I like the splash and ranged ones. Perhaps one can allow spells
requiring ranged weapons to be used with melee weapons. Combined with Reaver that will make for a very interesting hunter.
Some lifeleech option as well please. We will do tuning through mob numbers later." Then: "add something to help
compensate class weaknesses. A mobility option/skill at a price (you can Dodge - similar to panda roll, but shorter + you get
movement speed buff after, shortly), Bloodbound should maybe be 30%, looking at the others... Then some form of CC + upside
for classes that lack it (or stack even more). We will have to rebalance the game a bit so it's not too steamroll later."

Today in this core: no white hit lands during a cast or channel, and finishing most cast-time spells (Smite, Holy Fire)
resets the swing timer to full (`Spell::HandleAfterCast`, `IsAutoActionResetSpell`). A Smite-spamming priest with a 2.6 s
mace therefore almost never swings.

## Owner decisions (2026-12-03)
- Name: **Vows**. Any class may take any Vow.
- **One Vow** from level 20; a **second slot at level 80**, same pool (owner 2026-12-03).
- Vow skills cost nothing, cooldown only (owner 2026-12-04). Owner 2026-12-04: "proceed with all suggestions in the list -
  spell bounces and so forth, with the additional inventions for healers".
- Switching: free, out of combat; cooldown `Arpg.Vow.SwitchCooldown` - **0 for now** so the owner can test (planned 300).
- From level 20 (`Arpg.Vow.MinLevel`), second slot `Arpg.Vow.SecondSlotLevel` = 80.
- Numbers are starting points; tuning comes later through monster numbers.

## How it works
- Picked at the companion ("Vows" page: each Vow with its boon and price). `.arpg vow set|clear|info <char>` for tests.
- Each Vow = one **boon** (a mechanic or a big bonus) + one **price** (a malus you feel). Numbers in `arpg_vow`
  (`.arpg reload`). Stored per character (`character_arpg_vow`), restored at login.
- Shown as a permanent buff with the Vow's name; the companion page and `/vow` text list boon and price.
- Prices and simple boons reuse our effect lines (`Loot::ApplyEffectLines`: spell_power_pct, weapon_dmg_pct, armor_pct,
  cast_speed_pct, move_speed_pct, leech_pct, thorns_pct, ...) and, where no line exists, a client aura with our amount
  (as shrines do: damage taken, max health, healing received). The mechanics are new code, each behind a small hook.

## Catalogue
First build (owner): **Battle Caster, Glass Cannon, Juggernaut, Reaver, Volley, Gunslinger, Bloodbound, Tumbler, Warden**. Later: the rest.
Tumbler and Warden fill a class's gap (mobility, crowd control) - and stack on classes that already have it.

| Vow | Boon | Price | Mechanic work |
| --- | --- | --- | --- |
| **Battle Caster** | auto-attack keeps swinging while you cast or channel; finished casts no longer reset the swing; white hits +20% | -20% spell power and healing | core hook in Player::Update (swing while casting) and Spell::HandleAfterCast (no reset) |
| **Glass Cannon** | +20% damage done | +20% damage taken, -15% max health | effect lines / auras only |
| **Juggernaut** | +30% armour, crowd control on you lasts half as long | -20% damage done, -10% move speed | effect lines (armor, cc_reduction, move speed) |
| **Reaver** | weapon hits (melee and shots) splash 35% of their damage to enemies within 5 yd of the target | -15% damage to the main target | splash on weapon damage (ModifyMeleeDamage hook + area deal) |
| **Volley** | ranged weapon hits and shot abilities chain to a second enemy within 10 yd for 40% | -15% damage, -10% move speed | chain on ranged hit |
| **Gunslinger** | abilities that need a ranged weapon (all Hunter shots, Shoot, Throw) work with a melee weapon: they use its damage and reach 20 yd | Auto Shot is gone; -15% attack speed | client patch: SpellEquippedItems of those spells accept melee weapons; server CheckCast hook (only with the Vow), weapon damage from the main hand |
| **Bloodbound** | 10% of all damage you deal heals you (owner, corrected: 10%) | heals from others restore 30% less (own heals, potions, leech untouched) | leech lines + OnHeal hook |
| **Tumbler** | new skill **Dodge Roll**: a short roll forward (about half the Monk's Roll), then +40% move speed for 3 s; 15 s cooldown, usable by any class, also rooted-free on use | -10% max health | teach a skill while sworn: the Monk's Roll with a shorter duration server-side + a speed aura after; removed when the Vow goes |
| **Warden** | new skill **Shackle**: stun the target 3 s (30 s cooldown, 20 yd); and every stun, root, snare and fear you cast lasts 50% longer | -15% damage done | teach a stun spell while sworn; duration hook on auras the player applies (mechanic stun/root/snare/fear) |
| Arcing | single-target damaging spells jump to a second enemy for 40% | -15% spell damage | chain on spell hit |
| Pyre | critical hits explode for 30% of the hit to enemies within 8 yd | -10% critical strike chance | area deal on crit |
| Executioner | +30% damage to targets below 30% health (was 50, owner 2026-12-04) | -15% damage to targets above it | damage hook |
| Momentum | each second you keep moving: +5% damage, up to +25% | the stacks fall off after 2 s standing still; -10% damage while stationary | movement tracker |
| Echo | 15% chance a damaging spell fires again for free at 50% | +25% mana / energy / rage cost | spell hook, power-cost aura |
| Packleader | pets, guardians and totems +50% damage and health | your own damage -25% | pet damage hook |
| Phalanx | +10% block; blocked attacks strike back for 50% of the blocked amount | -20% move speed (needs a shield to matter) | block hook |
| Unstoppable | immune to snares and roots | -15% max health, -10% damage | mechanic immunity aura |

Hunter combo the owner pictured: **Gunslinger** (shots off a two-hander, 20 yd) with **Reaver** (every shot and swing
splashes) needs the second slot - until then it is one or the other.

## Balance (owner: "rebalance the game a bit so it's not too steamroll later")
Vows plus affixes plus Paragon stack up. Tuning comes after the first build, through monster numbers (health / damage per
level, Champion and Superunique multipliers, Rift growth), not by weakening Vows first. Track it as its own change
(m18-balance) once Vows are in play.

## Scope of the first build
- `arpg_vow` (id, name, text, boon/price effect lines and amounts, mechanic id), `character_arpg_vow` (guid, slot, vow,
  switched_at); `Arpg.Vow.*` (Enable, MinLevel 20, SwitchCooldown 300, SecondSlotLevel 0 = off).
- Companion "Vows" page; `.arpg vow set|clear|info <char>`; buff display.
- The nine first-build Vows. Gunslinger needs the client patch (SpellEquippedItems.dbc) - owner reinstalls the patch.
- Pure rules (splash share, chain share, cooldown, slot unlock) in `Core/Vows` with unit tests; one GM test per Vow that
  measures boon and price.

## Slices (owner: "first pass as you suggested, slim testing of this slice only, no bots on; if tests pass I check and we
## proceed down the list")
1. Framework + companion page + Glass Cannon, Juggernaut, Bloodbound (GM test 77-vows, bots off).
2. Battle Caster. 3. Tumbler, Warden. 4. Reaver, Volley. 5. Gunslinger (client patch). Then the "later" lists below.

## Recorded for later review (owner 2026-12-03)
### Bots with Vows
Tanks get **Juggernaut** by default. DPS draw from a small pool: Glass Cannon, Reaver (melee), Volley (ranged), Executioner.
Casters: Glass Cannon, Arcing, Battle Caster (only with a melee weapon equipped). Healers: Martyr's Oath, Sanctuary (below).
Assigned when a bot is created / levels into 20 and 80; never changes afterwards.

### Healer Vows (none yet - owner wants them)
| Vow | Boon | Price |
| --- | --- | --- |
| Martyr's Oath | heals on others +30% | heals on yourself -50% |
| Sanctuary | your single-target heals also heal everyone within 8 yd of the target for 25% | +20% mana cost |
| Overflow | overhealing becomes an absorb shield on the target (up to 30% of its health) | -15% healing |
| Zealot | 40% of the damage you deal heals the most injured other group member within 40 yd, never you (owner 2026-12-04) | -20% direct healing |
| Guardian Angel | once every 2 minutes an ally who would die is saved at 20% health | -10% max health, -10% healing |
| Field Medic | every 10 s your next heal is instant | -20% spell damage |

### DoT Vows
| Vow | Boon | Price |
| --- | --- | --- |
| Plaguebearer | when an enemy with your DoTs dies, they jump to 2 enemies nearby with their remaining time | -15% direct damage |
| Withering | DoT damage +40% | direct damage -30% |
| Lingering | DoTs last 50% longer | -15% haste |
| Contagion | each DoT tick splashes 20% to enemies within 5 yd | DoTs last 20% shorter |
| Fester | DoT ticks have a 15% chance to tick twice | +20% resource cost |
