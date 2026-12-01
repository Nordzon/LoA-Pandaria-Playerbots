## ADDED Requirements

### Requirement: No Death Knight spell before its level
A Death Knight SHALL NOT know or carry the aura of a spell before its `arpg_dk_spell_level` level, including Frost Presence
that the core casts on every new Death Knight; it is checked at login and on every level change.

#### Scenario: New Death Knight
- WHEN a new Death Knight logs in at level 1
- THEN `.arpg dk info` shows presence_aura=none and kit_early=0 (test-dk.ps1, arpg/tests/dk/75a-c)
