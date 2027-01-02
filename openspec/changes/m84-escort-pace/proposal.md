# m84-escort-pace: escorted quest NPCs run at the player's speed

## Why
Owner 2027-01-02: "can we generally make escort type quest NPC's move at player speed? They are a massive drag otherwise."
Most walk at 2.5 yd/s; a player runs at 7.

## What
- While an NPC travels its path for a player's escort quest it runs at the player's speed on foot (bonuses count, a mount does not),
  7 to 10 yd/s.
- It waits for a player who falls behind (slower from 25 yd, as good as standing from a third more; sooner while he fights).
- Only escorts: a script path that completes a quest the player has open. Town scenes, patrols, rides and flights keep their pace.
- `Arpg.Escort.MatchSpeed`, `.MaxSpeed`, `.WaitRange`, `.Exclude`.

## Out of scope
The timing and strength of ambushes; escorts whose only credit is a "kill credit" from a data script (kept as scripted).
