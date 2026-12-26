# m58-terrain-layers
Owner 2026-12-26: "Some of the shapes and fights are rather trivial with a bump of terrain somewhere." After looking at stacked shapes in
Zangarmarsh: "We need them a bit closer", "1 extra layer down", "build it and also foresee our damage element being spread like that".

- The client paints a shape only on ground within about 1.65 yd above or below the marker, whatever its size (owner's screenshots; the
  limit is probably inside the exe). So a shape is drawn in slices 3.3 yd apart that together cover the ground under it: at most two
  above and two below the middle one, one on flat ground.
- Split shapes (checkers, crosses, meteors, cones, triangles, wall): every piece at its own ground height, so few extra objects.
- The hit follows the same slices: inside the outline and on ground at a painted height. A jump does not help; 2.5 yd above the ground does.
- The ground is walked outwards from the middle, so an upper floor or the river below a bridge gets no slices of its own.
- Also for Lob pools and the Emberfall Spire's meteor. Settings `Arpg.Mechanic.Layers`, `LayerSpacing`, `LayersUp`, `LayersDown`.
- Client patch: red spilled over whole pieces of terrain while a fill was still small. Every picture of 32 pixels or less had colour at its
  edge, which the client repeats; now the edge is empty at every size.
- Not solved: cliffs higher than about 8 yd from the middle still cut a shape off.
