# m45-height-contour

Owner 2026-12-24: "can we draw hard shape outlines where the shapes cut off due to height? Instead of a fading shape, players will
see a thick contour" and "keep the vars and switches so we can remove or make thinner".

- The client fades a ground shape out a few yards above / below its height and that cannot be changed. The server knows the ground, so it
  finds the line where the ground leaves the slice that is hit (`Arpg.Mechanic.HitHeight`) and draws bars along it.
- Same colour as the shape; Lob pools too. No line at walls and ledges (the drawing ends hard there).
- Live settings: `Arpg.Mechanic.Contour`, `ContourPct`, `ContourThickness`, `ContourMaxPieces`, `ContourStep`, `Arpg.Lob.Contour`.
- New client art: 8 bar lengths x 8 colours x 10 strengths.
