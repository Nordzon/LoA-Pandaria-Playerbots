# m20b-warlock-tank: Demonology (Dark Apotheosis) as a real tank (owner 2026-12-05)

## Why
The owner wants to tank dungeons as a Demonology warlock. m20 gave Dark Apotheosis (DA, 114168) the tanks' -6% crit taken.
Compared with the 5.4 tanks DA still lacks health (no stamina bonus), armor (cloth), Vengeance and an active-mitigation
loop, so it feels like a caster in a stance. Owner reviewed a list (from an interview with Claude online) and decided 2026-12-05.

## Findings (5.4.8 data in our core)
| | Warlock DA | Guardian (Bear + Thick Hide) | Brewmaster (Sturdy Ox) |
| --- | --- | --- | --- |
| Stamina | none | +40% (1178) | +20% |
| Armor from items | +250% in Demon Form (Nether Plating, 54817 eff2), cloth | +330% on leather | - |
| Physical taken | -10% - mastery share (spell_warl_dark_apotheosis, eff1) | -12% | -25% all |
| Magic taken | -15% (eff6) | -25% | (in -25%) |
| Crit taken | -6% (m20 Demonic Hide 910170) | -6% | -6% |
| Threat | +600% (eff3), Provocation +200% | +600% | +600% |
| Vengeance | none | 84840 | 120267 |
- Mastery already protects in DA (physical reduction) - unchanged.
- Vengeance: `spell_common_vengeance` (spell_common.cpp) computes the 5.4 attack-power buff 132365 from damage taken,
  decaying over 20 s. Reused for a spell-power version.
- Fury Ward (119839, DA's Twilight Ward) absorbs M1 + 3 x spell power, so spell-power Vengeance also grows the shield.
- Demonic Slash 114175 generates 60 Demonic Fury. DA and Metamorphosis share a cooldown (kept).
- Dungeon Finder: the server maps Demonology to DPS (Player role by spec) and the client greys out the tank box for
  warlocks; patching the spec's role would make every Demonology warlock (bots too) a tank -> research first (phase 2).

## Scope - phase 1 (server only, no client patch)
1. **Vengeance as spell power** in DA: same events and decay as `spell_common_vengeance`, given as spell power at
   `Arpg.Warlock.VengeanceSpPct` (50) % of the plate tanks' amount; removed the moment DA ends (no carry into Metamorphosis).
   Threat stays +600%; lowered later only if threat becomes trivial.
2. **Stamina** +`Arpg.Warlock.TankStaminaPct` (25) % in DA.
3. **Armor**: extra item armor in DA (`Arpg.Warlock.TankArmorPct`), number set after measuring cloth vs a Guardian at equal
   item level (target: similar physical damage taken).
4. **Fury from damage taken** in DA: `Arpg.Warlock.FuryPerPctTaken` Demonic Fury per 1% of maximum health lost.
5. **Demonic Slash heals** for `Arpg.Warlock.SlashHealPct` (15) % of its damage (Vengeance grows it through the damage).
6. **Unending Resolve** cooldown `Arpg.Warlock.TankResolveCooldownSec` (120) while in DA (stock 180).
7. **Voidwalker** auto-cast taunt (Suffering) off while its master is in DA, so the pet doesn't pull aggro.

## Scope - phase 2 (needs the client patch; own tasks after phase 1 is played)
8. **Fury spend defensive** (Shuffle / Savage Defense style): new spell, 40 Fury -> 6 s of -25% physical damage taken
   (`Arpg.Warlock.GuardFuryCost`, `GuardMs`, `GuardPct`); holding Fury does nothing. Replaces an unused DA action-bar slot.
9. **AoE taunt on an existing warlock AoE** (owner: keep the class fantasy): Hellfire in DA taunts every enemy in its radius
   on its first tick (internal cooldown `Arpg.Warlock.TankAoeTauntCdMs`), no new button.
10. **Dungeon Finder tank role** for a warlock with Glyph of Demon Hunting only (route to research: add-on / server, not the
    spec role in the client).

## Out of scope
Dodge from intellect; Drain Life as "Death Strike"; mastery change; threat multiplier change.
