# m49-enhancement-weapon
**Why (owner 2026-12-25):** half of an Enhancement shaman's damage (Lightning Bolt, shocks, Fire Nova, Flametongue, totems) reads spell power = 65% of attack power (Mental Quickness) and ignores the weapon, so weapon upgrades and Cruel feel dead on it. "Inject some of the weapon damage through that enhancement passive ... converts final weapon damage into spell power, scaled with a coefficient".

**What:** the passive's percentage follows the final weapon damage of both hands (Cruel included) against a normal weapon of the level (`arpg_weapon_ref`, as m32 for Death Knights). A normal weapon = stock 65%; a weaker one counts as normal, so nobody is weaker than before and Cruel always adds (owner 2026-12-25: "no weapon should make them weaker"). Config: on/off, strength, floor, cap (`Arpg.Shaman.Weapon*`).

**How:** the aura's own amount is changed (checked once a second), so damage, healing, the character sheet and tooltips agree. No core change. Procs with "higher of attack power and spell power" stay on attack power for these shamans, so they get no hidden boost.

**Not in scope:** spell power gear / Of the Magus for Enhancement; Feral Spirits (attack power only).
