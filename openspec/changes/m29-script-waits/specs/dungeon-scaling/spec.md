## ADDED Requirements

### Requirement: Shorter stock dungeon waits
Stock instance script waits that mod_arpg overrides SHALL use the arpg.conf value; Uldaman's Ironaya seal SHALL open
`Arpg.Script.UldamanIronayaSealMs` (default 4000) ms after the Keystone is used; -1 SHALL keep the script's 27 s.

#### Scenario: Keystone
- WHEN a character uses the Keystone in Uldaman's Chamber of Khaz'Mul
- THEN Ironaya wakes and the seal opens about 4 seconds later (manual check: OWNER-CHECKS CB)
