## ADDED Requirements

### Requirement: Procs use a 20-80% chance scale with a global cooldown
Every chance-based exotic effect (on-hit / spell-hit procs, when-struck procs, crushing blow, heal procs) SHALL roll its
chance from its rank's window in `arpg_proc_rank` (rank 1 20-30% ... rank 6 70-80%; DoT-tick procs half) and SHALL never be
below 20% (DoT-tick 10%). Its damage SHALL be max(attack power, spell power) x a damage % rolled within +-10% of the rank's
value (50% ... 150%; DoT-tick 40% ... 120%). After any proc fires, no proc of that player SHALL fire for
`Arpg.Proc.GlobalCooldownMs` (1000). Chances of one effect from several sources SHALL add up to at most 100%.

#### Scenario: Chance window
- WHEN a rank 3 Blazing line is rolled
- THEN its chance is between 40% and 50% and its damage % between 81 and 99 (unit test)

#### Scenario: Global cooldown
- WHEN two procs would fire within 1 s with forced procs
- THEN only the first deals damage and the event log shows one proc (GM test)

#### Scenario: Higher power stat
- WHEN a character has 5000 attack power and 8000 spell power and a 100% damage proc fires
- THEN it deals 8000 before mitigation (GM test)

### Requirement: DoT ticks can proc
A periodic damage tick of a player SHALL roll that player's DoT-tick procs (`dot_proc_nova`, `dot_proc_chain`,
`dot_proc_spread`) under the same global cooldown.

#### Scenario: Tick proc
- WHEN a character with a forced `dot_proc_nova` line has a DoT ticking on a target with an enemy next to it
- THEN the event log shows "proc dot_nova" with 2 targets (GM test)

### Requirement: Existing items move to the new scale
Proc affix lines on items that exist before this change SHALL get a chance and damage from their stored tier on the new
scale, and their tooltip lines SHALL show the new values.

#### Scenario: Migrated item
- WHEN an item with a tier 2 Shocking line from before the change is inspected
- THEN `.arpg affix info` shows a chance of 30-40% (GM test)
