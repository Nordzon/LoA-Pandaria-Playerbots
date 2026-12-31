# m79-blank-weapon-stats
Why: owner 2026-12-31 on The Willbreaker (blank, +129 Intellect) and Greatstaff of the Leviathan (+120): "The intellect line on this seems quite
broken, no?" The generator gave an original without a main stat 55% of ALL its stats added up, spell power (190) and bonus armour (103) included.
And no Intellect blank had the spell power every real caster weapon has (190 at item level 115, 6,564 at 489).

Scope (owner: "rebuild them, yeah"), weapons only, `gen_blank_bases.py` -> `2026_11_27_03_arpg_blank_bases.sql`:
- Main stat / Stamina stand-in: spell power and bonus armour do not count; ranged attack power, and attack power beside bonus armour, count half (40 blanks).
- Intellect weapons for level 11+ get a third line, the spell power of a real caster weapon of that item level and quality (103 blanks).
- Ids stay, so weapons already in bags change too and keep their affixes. `.arpg blank stats <id>` shows a blank's lines.
Not in scope: armour, jewellery, off-hand-only weapons (real off-hands have no spell power), attack power weapons that were in line.
