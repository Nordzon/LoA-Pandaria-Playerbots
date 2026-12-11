# m17b-vows-more: second batch of Vows, Vow rules, Vow window

## Why
Owner 2026-12-04, after playing m17-vows: Pyre's price (-10% crit chance) erases the boon early; tanks need a magic-damage Vow;
mana casters need resource Vows (trade damage for mana), unavailable to energy / rage classes; Vows that cost resources need an
answer for Death Knights; the gossip list is too long for boon + price, so a window should show it; and ten more Vows that
change mechanics, each answering a weakness MoP-era guides and tier lists name for some classes.

## Scope
### Slice 1 (numbers + simple Vows)
- **Pyre** (owner: option A): price becomes "your critical hits deal 170% instead of 200%" (aura MOD_CRIT_DAMAGE_BONUS -15,
  template 45004); explosion 30% -> 35% (`Arpg.Vow.PyrePct`). Both price and boon grow with crit chance.
- **Executioner** +50% -> +30% (`Arpg.Vow.ExecuteBonusPct`, done live 2026-12-04).
- **Spellward** (new, id 29): -15% magic damage taken (template 498) | price -10% maximum health (template 43833).
- **Mana Vows** (new, only for characters whose spec spends mana; hidden / refused otherwise):
  - **Ascetic** (30): spells cost 30% less mana | -15% damage and healing done.
  - **Meditation** (31): +50% mana regeneration | -10% damage and healing done.
- **Rule column** `arpg_vow.requires`: '' (anyone) | 'mana' (spec spends mana: not Warrior, Rogue, Hunter, Death Knight,
  Feral, Guardian, Brewmaster, Windwalker) | 'no_mana' (the opposite). Pure rule `Core::VowAllowed(class, spec, requires)`.
- **Bug found**: the Vow buffs' server rows dropped the template's power mask (MiscValueB) for "more cost" prices, so Echo,
  Sanctuary and Fester cost nothing extra on the server. Fixed: cost auras carry mana | rage | focus | energy | runic power for
  prices, mana only for the mana Vows.
- **Death Knights and cost Vows** (owner question): runes cannot be priced, runic power can. A cost price (Echo, Fester) makes
  a DK's runic-power spenders 25% dearer: a real price, so no DK ban. Pure mana Vows are 'mana' only (DKs never see them).

### Slice 2: ten mechanic Vows (class weaknesses)
| # | Vow | Boon | Price | Weakness it answers (MoP guides / tier lists) |
| --- | --- | --- | --- | --- |
| 32 | Spellstride | cast while moving | -15% spell damage and healing | casters punished by movement (Marksmanship, Arcane, Destruction, Elemental, Shadow) |
| 33 | Flanker | abilities that need you behind the target work from any side (Backstab, Ambush, Shred, Ravage, Garrote) | -10% damage done | Rogues / Ferals solo: monsters face you |
| 34 | Opening Salvo | +40% damage to an enemy for the first 5 s after you first hit it (DoTs snapshot it) | -10% damage to it afterwards | slow ramp (Affliction, Shadow, Destruction, Feral bleeds) in short ARPG fights |
| 35 | Overdrive | +30% rage, energy, focus and runic power generation, runes refresh 30% faster (not for mana specs) | +15% damage taken | resource starvation (Rogues, Windwalker, Arms/Fury at low gear, Frost/Unholy runes) |
| 36 | Ravenous | every kill heals 8% of max health and refunds 15% of your main resource | -10% maximum health | no self-healing (Rogue, Warrior, Hunter, Feral, DK) |
| 37 | Soulbond | your pets take 60% less damage | you take 30% of the damage they would have taken | pets dying in AoE (Hunter, Warlock, Unholy) |
| 38 | Restless | every kill takes 3 s off your cooldowns longer than 30 s | -10% damage done | burst-window specs (Ret, Fire, Arms, Feral) wasting long cooldowns |
| 39 | Chain Reaction | overkill damage + 20% of the killing blow jumps to the nearest enemy within 10 yd | -10% damage to elites and bosses | single-target specs in packs (Frost Mage, Assassination, Marksmanship, Arms) |
| 40 | Charger | skill Charge for any class (8-25 yd, 15 s cooldown) | -10% maximum health | no gap closer (Death Knight, Retribution, Enhancement, casters' pets) |
| 41 | Purifier | every 8 s one harmful magic / curse / poison / disease on you is removed | -10% healing received | no self-dispel (Warrior, Rogue, Hunter, Death Knight, Warlock) |
Plus **Blood Magic** (42, mana): spells cost half the mana | the other half is paid with health (2 health per mana).
Plus **Bodyguard** (43, mechanic, owner 2026-12-06 "something for the healers"): a Voidwalker-like follower (our creature
1000011, AI npc_arpg_bodyguard, any class next to its own pet) at the character's level, health = 100% of the owner's, taunts
(Suffering) an enemy on the owner / group / pets every 8 s, Torment for 40 energy | -25% maximum health. Arpg.Vow.Bodyguard*.
Plus **Mender** (44, mechanic, owner 2026-12-11 "a healer pet for DPS that need help with content, mana constrained like an imp"):
a ranged healer follower (our creature 1000012, a Faerie Dragon copy, AI npc_arpg_mender) at the character's level, health 60% of
the owner's; Greater Heal (35% of the target's health) on the lowest of owner / group / pets under 60% (85% out of combat), Shadow
Word: Pain on up to 3 enemies, Holy Smite; 100 mana, 3/s in combat. Owner same evening, "mostly a healer": Renew (15 mana, 4% per
tick) early on anyone under 85%, damage only while 70 mana stays left | -25% maximum
health, Summon Mender (910148) after a death. Shares the Bodyguard's summon / follow code. Arpg.Vow.Mender*.
(First idea "out of mana, pay with health" is impossible: the client itself refuses a cast without enough mana.)
Spellstride: "cast while moving" (aura 330) only affects spells of the aura spell's own class family, so each class gets a
helper buff (910150 + class id) with that family and an all-ones class mask; the Vow buff carries the price.
Overdrive: energy / focus regeneration auras on the buff (the client predicts them), rage / runic power gains via the core
hook PowerGain, runes via RuneRegenRate.

### Slice 3: Vow window (addon ArpgUI)
The companion's "Vows" option opens a window (like the Workbench): both slots, a tab per group (General, Healer, Damage over
time, Mana, Mechanics), each Vow with icon, boon, price; Vows the character cannot take are greyed with the reason ("needs
mana", "slot 2 opens at level 80"); Swear / Give up buttons. Messages `ARPGO|...` (ARPGV is the loot preview) (server -> addon), `.vow ui ...` commands back.
The gossip pages stay as a fallback (grouped, so no page passes the 64-item gossip limit).

## Out of scope
Per-spec numbers; new Vows beyond these; slot 3.
