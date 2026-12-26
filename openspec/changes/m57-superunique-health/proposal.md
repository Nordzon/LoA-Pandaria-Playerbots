# m57-superunique-health
Owner 2026-12-26: "Let's also add a difficulty slider for superunique HP with boni - up to 200%", and the skill warnings are "too low
on the screen ... I tried using the DBM control and I don't think it had an effect" (they are ArpgUI's own text, not DBM's).

- Difficulty panel, new row **Superunique health**: 100 / 125 / 150 / 175 / 200 % of normal, per character. Several players: the average.
- Per step: +25% kill XP, +25% Salvaged Essences, 25% chance of one more item, +3 points from green to blue, Unique chance +25% of
  itself. At 200%: XP and essences x2, 4 items instead of 3, Unique x2. Comes on top of the monster-level slider and the tier.
- Health only, no damage. A living Superunique nobody fights follows the slider within a second or two; once in a fight or hurt it stays,
  and the rewards follow the health it had.
- Numbers: `Arpg.Difficulty.Superunique*`. Not for Champions or dungeon bosses.
- Skill warnings: near the top of the screen; `/arpgmech move` drags them, `/arpgmech reset` puts them back.
