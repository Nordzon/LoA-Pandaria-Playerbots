## ADDED Requirements

### Requirement: Demonic Slash charge refill
Demonic Slash charges SHALL refill one at a time every `Arpg.Warlock.SlashRechargeMs` milliseconds (0 = stock 4500), on the
server and in the client patch.

#### Scenario: faster refill
- WHEN the server runs with SlashRechargeMs 3000
- THEN `.arpg warlock info <char>` reports `slash_charges=3 slash_recharge_ms=3000`

### Requirement: Demonic Siphon single-target bonus
When a Demonic Siphon hits exactly one enemy its damage (upfront and over time) SHALL be multiplied by `single_target_mult`
(arpg_warlock_siphon), and the warlock's healing SHALL stay what a x1 Siphon would give. With two or more enemies it SHALL be x1.

#### Scenario: one enemy, then two
- WHEN a Siphon hits one enemy with single_target_mult 2
- THEN the result reports `targets=1 ... single_mult=200`
- WHEN a second enemy stands in range
- THEN the next Siphon reports `targets=2 ... single_mult=100`

### Requirement: Siphon ticks roll DoT-tick procs
Each Demonic Siphon damage-over-time tick SHALL roll the warlock's DoT-tick item procs (Withering, Blighted, Contagion).

#### Scenario: Withering on a tick
- WHEN the warlock carries dot_proc_nova 100% and a Siphon stack ticks
- THEN the event recorder shows `fx proc dot_nova`

### Requirement: Molten Core instant Soul Fire
A Molten Core proc SHALL cut Soul Fire's cast time by `Arpg.Warlock.MoltenCoreCastPct` percent (100 = instant, 0 = stock 50),
and an instant Soul Fire SHALL always crit (owner 2026-12-29); with `Arpg.Warlock.MoltenCoreNormalCrit` 1 it SHALL roll an ordinary
spell crit instead.

#### Scenario: instant and a sure crit
- WHEN the character carries Molten Core
- THEN `.arpg warlock info` reports `soulfire_cast_ms=0`
- WHEN an instant Soul Fire hits an enemy
- THEN the event recorder shows `soulfire instant stock crit=1`
- WHEN the same happens with `Arpg.Warlock.MoltenCoreNormalCrit` 1
- THEN it shows `soulfire instant crit_chance=<the character's crit chance>` (not 100)

### Requirement: Wild Imp threat in Dark Apotheosis
While the warlock is in Dark Apotheosis and `Arpg.Warlock.ImpThreatToOwner` is 1, the threat the warlock's Wild Imps make SHALL
go to the warlock; outside the stance the imps SHALL keep their own threat.

#### Scenario: the tank holds the mob
- WHEN a Wild Imp of a warlock in Dark Apotheosis hits an enemy
- THEN the event recorder shows `imp_threat to_owner=1` and the enemy's threat on the warlock is above 130% of its threat on the imps
