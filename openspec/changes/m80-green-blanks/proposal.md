# m80-green-blanks
Why: owner 2027-01-01: quest rewards in Borean Tundra, turned into our blank bases, are item level 62. Green originals above 60 come with random suffixes,
which the generator skips, so levels 61-90 had one green blank in all; every green reward, drop, craft and shop purchase there fell back to the 51-60 ones.

Scope: `gen_blank_bases.py` adds 399 greens, one for every slot / type / bracket that has a blue blank: the blue one quality down (stats / 1.2), at the item
level greens have there (114 / 182 / 429). Ids appended, older blanks unchanged. And a quest reward is never swapped for a blank of a lower item level.
Not in scope: item level 58-64 greens already in bags (owner asked).
