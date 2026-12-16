## ADDED Requirements

### Requirement: Companion glyph shop
The loot companion SHALL offer a "Glyphs" menu item (when `Arpg.GlyphShop.Enabled`) that opens a vendor window selling
every Inscription-crafted glyph of the player's class at its stock price, from the hidden vendor
`Arpg.GlyphShop.VendorBase` + class id.

#### Scenario: Class glyphs only
- WHEN a character opens "Glyphs" on the companion
- THEN the vendor list holds 35-49 glyphs, all usable by the character's class, none of another class

#### Scenario: Shop off
- WHEN `Arpg.GlyphShop.Enabled` is 0
- THEN the companion menu shows no "Glyphs" item
