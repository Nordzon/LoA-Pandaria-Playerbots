## ADDED Requirements

### Requirement: Warlock tank Vengeance
While a warlock is in Dark Apotheosis, damage taken from creatures SHALL build a spell-power Vengeance buff computed like the
5.4 tank Vengeance (decay over 20 s) at `Arpg.Warlock.VengeanceSpPct` percent of that amount, and the buff SHALL be removed
the moment Dark Apotheosis ends.

#### Scenario: Vengeance builds and stays in the stance
- WHEN a warlock in Dark Apotheosis is hit by a creature
- THEN they carry the spell-power Vengeance buff with an amount above 0
- AND WHEN Dark Apotheosis ends (or Metamorphosis replaces it)
- THEN the buff is gone at once

### Requirement: Warlock tank stamina, armor and resolve
While in Dark Apotheosis a warlock SHALL have `Arpg.Warlock.TankStaminaPct` percent more stamina, `Arpg.Warlock.TankArmorPct`
percent more armor from items, and Unending Resolve SHALL have a `Arpg.Warlock.TankResolveCooldownSec` second cooldown.

#### Scenario: Stance bonuses
- WHEN a warlock enters Dark Apotheosis with TankStaminaPct 25
- THEN their stamina is 25% higher than before, and back to the old value when the stance ends
- WHEN they use Unending Resolve in Dark Apotheosis
- THEN its cooldown is 120 seconds

### Requirement: Warlock tank fury and self-healing
While in Dark Apotheosis a warlock SHALL gain `Arpg.Warlock.FuryPerPctTaken` Demonic Fury per 1% of maximum health lost to
damage, and Demonic Slash SHALL heal them for `Arpg.Warlock.SlashHealPct` percent of the damage it deals.

#### Scenario: Fury on hit, heal on slash
- WHEN a warlock in Dark Apotheosis loses 10% of maximum health to a creature's hit with FuryPerPctTaken 3
- THEN their Demonic Fury is 30 higher
- WHEN their Demonic Slash deals 1000 damage with SlashHealPct 15
- THEN they are healed for 150

### Requirement: Warlock tank pet does not taunt
While its master is in Dark Apotheosis a Voidwalker SHALL NOT auto-cast its taunt; auto-cast SHALL return when the stance ends.

#### Scenario: Voidwalker taunt off
- WHEN a warlock with a Voidwalker enters Dark Apotheosis
- THEN Suffering's auto-cast is off, and on again after the stance ends
