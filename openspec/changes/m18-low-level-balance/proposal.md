# m18-low-level-balance: tougher early game, fewer early blues, livelier Superuniques

## Why
Owner 2026-12-04: "the lower levels are a bit too easy with the Blues we're handing out" - players got much stronger than base
MoP (affixes on everything, quest rewards rolling the most affixes, extra blues from chains / Champions / Superuniques) while
monsters only got a little harder. Endgame stays as it is; crafting / Workbench stays as it is ("players can still grind up").

## What changes (all numbers in arpg.conf / code defaults, owner-approved)
1. **Overland monsters**: scale to player +2 .. -1 levels (was +1 .. -4: `Arpg.Scale.LevelBelowMin -2`, `LevelBelowMax 1`) and
   +10% health / damage (`Arpg.Scale.HealthMod` / `DamageMod` 1.1; Champions and Superuniques too, dungeons untouched).
2. **Superunique ground skills**: two more, small ones, per Superunique (shapes different from its big pair, `Core::PickFour`).
   Cycle small A, big A, small B, big B, each 3-5 s after the previous went off (first 3-5 s into the fight).
   Small: 2 s cast (`Arpg.Mechanic.SmallCastMs`), always interruptible, 50% of MAXIMUM health (`SmallHitPct`).
   Big: unchanged (90% of current health, one interruptible + one not, cast 5.0 -> 3.4 s by level).
3. **Superunique crowd-control resistance**: stuns, fears, roots, snares, confuses, silences and interrupt school lockouts
   last 70% / 90% / 99% shorter for the 1st / 2nd / 3rd+ one within 10 s of the previous (all players together;
   `Arpg.Superunique.CcReduction`, `CcWindowMs`). The interrupt itself always stops the cast. Core hook
   `ArpgHooks::InterruptLockout` in Spell::EffectInterruptCast.
4. **Items**: quest reward blanks and chain rewards roll a normal affix count below level 60 (`Arpg.Quest.FullAffixLevel`;
   the most from 60); a blue chain reward is green below level 20 (`Arpg.Quest.ChainBlueLevel`; epic chains unchanged);
   Superunique drop table at level 1 95/4/1 (was 90/9/1), Champion 98/2/0 (was 95/5/0); level 50 / 90 points unchanged.

## Out of scope
Endgame tuning, dungeons, crafting / Workbench, Vows.
