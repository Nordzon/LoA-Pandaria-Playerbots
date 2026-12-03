## ADDED Requirements
### Requirement: Swing log
With `Arpg.Test.SwingLog` = 1 the server SHALL write one "[ARPG] swing" line to the server log for each attack, stop-attack,
equip, swap or sell packet a real player's client sends, with the character's victim, melee state, swing timers and weapons,
and SHALL log the attack answers it sends that player for 3 seconds afterwards.

#### Scenario: Attack after a weapon swap (manual check)
- WHEN the owner equips a weapon from his bags and then attacks a mob
- THEN Server.log has "[ARPG] swing <name> recv CMSG_AUTOEQUIP_ITEM", then "recv CMSG_ATTACKSWING" and "send SMSG_ATTACKSTART"

### Requirement: Damaging spells start the swing
With `Arpg.Combat.SpellStartsAttack` = 1, when a real player casts a non-triggered spell with a damage component (direct or
over time) at a hostile unit and is not swinging at it 600 ms later, the server SHALL start the auto-attack on that unit
from any range. It SHALL NOT do so for spells that apply crowd control broken by damage (Sap, Polymorph, Sleep, Fear,
charm, ...) nor while the target is held by such crowd control.

#### Scenario: Spell pull (manual check AQ)
- WHEN the owner pulls a mob with Icy Touch from range and walks up without right-clicking
- THEN white hits start once he is in reach

#### Scenario: Sap keeps the target asleep (manual check AQ)
- WHEN a player Saps a mob
- THEN no auto-attack starts and the mob stays sapped
