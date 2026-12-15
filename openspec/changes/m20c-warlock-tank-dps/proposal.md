# m20c-warlock-tank-dps: single-target damage for the Dark Apotheosis tank (owner 2026-12-15)

## Why
Owner: a level-53 Brewmaster (Mordo) feels much stronger than the Warlock tank (Ranira), above all on one target.
Model (2026-12-15, PROGRESS log): Dark Apotheosis ~350 DPS on a dummy / ~790 tanking vs the Monk's ~1000 + weapon procs.
Demonic Slash is 0.666 x spell power with 3 charges refilling every 4.5 s (5.4.8 SpellCategory 1358), so a 4th charge adds
no sustained damage; the refill time is the lever. Demonic Siphon is an AoE that does nothing special on one target, and its
damage-over-time ticks are dealt by our code (not an aura), so the warlock's DoT-tick item procs never fired from them.

## Scope (owner picked 2026-12-15: "implement as suggested" + Molten Core)
1. **Demonic Slash refill** `Arpg.Warlock.SlashRechargeMs` (3000; stock 4500): server in memory (SpellCategory 1358) +
   client patch SpellCategory.dbc row so the client's charge display agrees.
2. **Siphon on one enemy** x `single_target_mult` (2, `arpg_warlock_siphon`): upfront hit and DoT; the heal stays what x1
   would give. ArpgUI Siphon tooltip shows the single-target numbers.
3. **Siphon DoT ticks roll the DoT-tick procs** (Withering / Blighted / Contagion) like any DoT.
4. **Molten Core makes Soul Fire instant** `Arpg.Warlock.MoltenCoreCastPct` (100; stock 50) - a "press on proc" button.
   Owner (2026-12-15): such a Soul Fire is **not a sure crit**, it rolls an ordinary crit
   (`Arpg.Warlock.MoltenCoreNormalCrit` 1). Upstream touch: `ArpgHooks::SpellCritRoll` after the crit roll in Spell.cpp.
   Applies to every Demonology warlock (Molten Core is Demonology-wide), not only in Dark Apotheosis.
5. **Wild Imps' threat is the warlock's** in Dark Apotheosis (owner 2026-12-15: imps pulled aggro off the tank):
   `Arpg.Warlock.ImpThreatToOwner` (1). Core threat redirect registered on each imp hit, before its threat lands.

## Out of scope
4th Slash charge (no sustained gain); attack power vs spell power on item procs (all casters, later topic).
