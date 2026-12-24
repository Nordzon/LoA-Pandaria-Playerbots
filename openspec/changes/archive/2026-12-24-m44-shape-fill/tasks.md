# m44-shape-fill tasks
- [x] 1 Generator: outline / fill textures, strength and fill-time variants; read back from the built patch
- [x] 2 Core: fill pieces, visual numbers + unit tests (pieces together = outline)
- [x] 3 Skills, Lobs, `.arpg test shape`; settings; shapes on by default; `99-ground-shapes.gmtest`
- [x] 4 Client patch installed (old one: `backups\wow-update-enUS-20000.before-m44.MPQ`)
- [x] 5 Build, restart, new test, full run
- [x] 6 Owner looked (2026-12-24): very happy with the clarity; cave floor / split shapes not mentioned separately
- [x] 6b Big shapes sank into uneven ground (owner 2026-12-24): model height range did not help, the client paints a slice a few yd high
- [x] 6c Damage and pools only as high as the drawing (`Arpg.Mechanic.HitHeight`); measure the slice with `ShapeLift`; restart, full run
- [x] 7 Published to friends (2026-12-24 16:52), m43 + m44 deltas merged, archived
