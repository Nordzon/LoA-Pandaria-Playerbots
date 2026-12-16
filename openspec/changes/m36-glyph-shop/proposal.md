# m36-glyph-shop: glyphs from the companion

## Why
Owner 2026-12-16: "I want a glyph shop for the pet as there's no real economy to make these for me." Single player, no
scribes, glyphs come only from Inscription. The companion already sells mounts for gold; it can sell the class's glyphs.

## Scope
- Companion menu item "Glyphs" opens a vendor window with the player's class glyphs.
- One hidden vendor per class (`creature_template` 1000500 + class, copy of the companion template, npcflag vendor),
  stocked by `sql/tools/gen_glyph_shop.py` with every Inscription-crafted glyph of that class at its stock buy price.
  Crafted-only keeps out deprecated / test glyphs (some live drop-only glyphs, e.g. Glyph of Angels, stay out too).
- Config `Arpg.GlyphShop.Enabled`, `Arpg.GlyphShop.VendorBase` (1000500).
- Test command `.arpg test glyphshop <char>`, GM test line in `35-mount-shop`.

Out of scope: glyph prices tuned to the ARPG economy (stock prices, mostly 4 silver; change in the generator if wanted).
