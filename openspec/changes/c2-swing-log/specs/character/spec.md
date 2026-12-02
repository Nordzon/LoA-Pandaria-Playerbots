## ADDED Requirements
### Requirement: Swing log
With `Arpg.Test.SwingLog` = 1 the server SHALL write one "[ARPG] swing" line to the server log for each attack, stop-attack,
equip, swap or sell packet a real player's client sends, with the character's victim, melee state, swing timers and weapons,
and SHALL log the attack answers it sends that player for 3 seconds afterwards.

#### Scenario: Attack after a weapon swap (manual check)
- WHEN the owner equips a weapon from his bags and then attacks a mob
- THEN Server.log has "[ARPG] swing <name> recv CMSG_AUTOEQUIP_ITEM", then "recv CMSG_ATTACKSWING" and "send SMSG_ATTACKSTART"
