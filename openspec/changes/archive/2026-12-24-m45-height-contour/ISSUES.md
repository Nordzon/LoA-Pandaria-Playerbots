# Archived with issues (2026-12-24) - switched off, spec delta not merged

Owner: "they look super goofy. Let's just turn that off now. [...] Archive the change as having issues and to be revisited down the line if
there's no other significant work." Everything is still in the code and the client patch, off through `Arpg.Mechanic.Contour 0` and
`Arpg.Lob.Contour 0`.

Seen on rough ground (Blasted Lands, screenshots):
1. Whole terrain triangles are tinted around the line pieces. Likely cause, not tested: the client draws ground art on every terrain
   triangle it touches and repeats the texture's border outside of it. The bar textures have only about one empty pixel at their ends
   (`EXTENT` of `bar*` in `ground_shapes.py`), so the smaller mip levels have colour on the border. The big shapes have a wider empty border.
   First thing to try: an empty border in every mip level (or no mips).
2. Lines are thick and stretched on steep ground (projected from straight above).
3. Many crossing pieces on bumpy ground; the big rings hit the limit of 40.
4. Cost about 5-6 ms per 40 yd shape (one short measurement), mostly ground height lookups; `ContourStep` helps.
