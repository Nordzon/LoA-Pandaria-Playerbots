"""Generates sql/world/2026_11_27_03_arpg_blank_bases.sql: typed blank bases (owner 2026-11-22 BALANCE 8c, use decided
2026-11-27: "all of these" = drops, crafting targets and the companion's essence shop).

A blank base is a copy of a real, droppable item (same look, armour / weapon damage, sockets, quality) that keeps only two
stat lines: its armour type's main stat + Stamina, at the original's own values. Everything else comes from affixes, and a
dropped or bought blank always rolls the most affixes for its quality (mod_arpg Loot/Blanks).
Intellect weapons also carry the spell power a real caster weapon of that item level, quality and hand has (m79).

One blank per (slot, item class/subclass, quality, 10-level bracket of RequiredLevel, main stat variant); the original is the
candidate whose RequiredLevel is highest in the bracket. Ids FIRST_ID+ (custom item range, below the mount copies at 800000).
Idempotent; re-run after a world DB update. Usage: py -I gen_blank_bases.py
"""
import bisect
import os
import statistics
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
OUT = os.path.join(HERE, '..', 'world', '2026_11_27_03_arpg_blank_bases.sql')

FIRST_ID, LAST_ID = 710000, 799999
STR, AGI, INT, STA = 4, 3, 5, 7
ATTACK_POWER, RANGED_AP, SPELL_POWER, EXTRA_ARMOR = 38, 39, 45, 50
BRACKET = 10
DESCRIPTION = 'Blank base: always rolls the most affixes for its quality.'

# Armour (class 4): inventory types that get blanks, and the main stats per armour subclass.
ARMOR_SLOTS = (1, 3, 5, 6, 7, 8, 9, 10, 20)          # head shoulder chest waist legs feet wrist hands robe
ARMOR_MAIN = {1: (INT,), 2: (AGI, INT), 3: (AGI, INT), 4: (STR, INT)}
JEWELRY_SLOTS = (2, 11, 16)                           # neck, finger, back (any armour subclass)
SHIELD_SUB, HELD_INV = 6, 23
# Weapons (class 2): subclass -> main stats.
WEAPON_MAIN = {0: (STR, AGI), 1: (STR,), 2: (AGI,), 3: (AGI,), 4: (STR, INT), 5: (STR,), 6: (STR, AGI), 7: (STR, AGI, INT),
               8: (STR,), 10: (INT, AGI), 13: (AGI,), 15: (AGI, INT), 18: (AGI,), 19: (INT,)}


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, check=True).stdout
    return [line.split('\t') for line in out.splitlines() if line]


def mains_for(cls, sub, inv):
    if cls == 2:
        return WEAPON_MAIN.get(sub, ())
    if inv in JEWELRY_SLOTS:
        return (STR, AGI, INT)
    if sub == SHIELD_SUB:
        return (STR, INT)
    if inv == HELD_INV:
        return (INT,)
    if inv in ARMOR_SLOTS:
        return ARMOR_MAIN.get(sub, ())
    return ()


stat_cols = ', '.join('stat_type%d, stat_value%d' % (i, i) for i in range(1, 11))
# Droppable = appears in a loot table (as Loot/Substitution's candidate index); read separately, the IN (... UNION ...) form
# takes minutes.
drops = set()
for table in ('creature_loot_template', 'reference_loot_template', 'gameobject_loot_template'):
    drops.update(int(r[0]) for r in q('SELECT DISTINCT item FROM %s' % table))
rows = [r for r in q("SELECT entry, class, subclass, InventoryType, Quality, RequiredLevel, %s, ItemLevel FROM item_template "
                     "WHERE entry < %d AND class IN (2, 4) AND Quality BETWEEN 2 AND 4 AND RequiredLevel BETWEEN 1 AND 90 "
                     "AND RandomProperty = 0 AND RandomSuffix = 0 ORDER BY entry" % (stat_cols, FIRST_ID))
        if int(r[0]) in drops]



def plain_budget(cls, stats):
    """(for the main stat, for Stamina): the stat total an original without such a line stands for. Weapons (m79, owner
    2026-12-31, The Willbreaker's 129 Intellect): spell power and bonus armour come in far bigger numbers than stats and do not
    count; ranged attack power, and attack power next to bonus armour (feral staves), counts half."""
    total = sum(stats.values())
    if cls != 2:
        return total, total
    big = stats.get(SPELL_POWER, 0) + stats.get(EXTRA_ARMOR, 0)
    half = stats.get(RANGED_AP, 0) + (stats.get(ATTACK_POWER, 0) if big else 0)
    return total - big - (half + 1) // 2, total - big


best = {}   # (inv, class, sub, quality, bracket) -> (requiredLevel, entry, main value, stamina)
base_ilvl = {}   # original entry -> ItemLevel
for r in rows:
    entry, cls, sub, inv, quality, req = (int(x) for x in r[:6])
    base_ilvl[entry] = int(r[-1])
    if not mains_for(cls, sub, inv):
        continue
    stats = {}
    for i in range(10):
        t, v = int(r[6 + 2 * i]), int(r[7 + 2 * i])
        if t and v > 0:
            stats[t] = stats.get(t, 0) + v
    total = sum(stats.values())
    if total <= 0:
        continue   # stat-less originals (some low greens) have no budget to copy
    total, total_sta = plain_budget(cls, stats)
    main = max(stats.get(STR, 0), stats.get(AGI, 0), stats.get(INT, 0)) or max(1, (total * 55 + 99) // 100)
    sta = stats.get(STA, 0) or max(1, (total_sta * 45 + 99) // 100)
    key = (inv, cls, sub, quality, (req + BRACKET - 1) // BRACKET * BRACKET)
    if key not in best or (req, -entry) > (best[key][0], -best[key][1]):
        best[key] = (req, entry, main, sta)

blanks = []   # (id, base, inv, class, sub, quality, bracket, main stat, main value, stamina)
nid = FIRST_ID
for key in sorted(best):
    inv, cls, sub, quality, bracket = key
    req, entry, main, sta = best[key]
    for stat in mains_for(cls, sub, inv):
        blanks.append((nid, entry, inv, cls, sub, quality, bracket, stat, main, sta))
        nid += 1
# Down-scaled blues / epics (change m10-quest-loot, owner 2026-11-29 "Can we have down-scaled Epics/Blues for lower
# levels?"): where a slot / type / bracket has no real blue or epic, a copy of the best lower-quality one there, raised to
# that quality with its two stat lines scaled. Appended AFTER the blanks above so their ids (in players' bags) stay.
QUALITY_SCALE = {(2, 3): 1.20, (3, 4): 1.20, (2, 4): 1.44}
groups = sorted({(inv, cls, sub, bracket) for (inv, cls, sub, quality, bracket) in best})
scaled = 0
for inv, cls, sub, bracket in groups:
    for quality in (3, 4):
        if (inv, cls, sub, quality, bracket) in best:
            continue
        src = None
        for sq in range(quality - 1, 1, -1):
            if (inv, cls, sub, sq, bracket) in best:
                src = sq
                break
        if src is None:
            continue
        req, entry, main, sta = best[(inv, cls, sub, src, bracket)]
        f = QUALITY_SCALE[(src, quality)]
        main, sta = max(1, int(round(main * f))), max(1, int(round(sta * f)))
        for stat in mains_for(cls, sub, inv):
            blanks.append((nid, entry, inv, cls, sub, quality, bracket, stat, main, sta))
            nid += 1
            scaled += 1
# Strength mail up to level 40 (Warriors / Paladins wear mail with Strength until 40): the mail groups above only have
# Agility / Intellect variants; appended for the same reason (stable ids).
for b in list(blanks):
    bid, base, inv, cls, sub, quality, bracket, stat, main, sta = b
    if cls == 4 and sub == 3 and inv in ARMOR_SLOTS and bracket <= 40 and stat == AGI:
        blanks.append((nid, base, inv, cls, sub, quality, bracket, STR, main, sta))
        nid += 1
        scaled += 1
# Level-scaled blanks (owner 2026-12-03: a Level 10 Workbench leather helm came out as an item level 35 helm - the base game
# has no helms / necklaces below ~21, no shoulders below ~11, so the lowest real one was used). For each slot / type /
# quality, every 10-level bracket below its lowest real one gets a copy of that lowest blank at the bracket's normal item
# level (the highest ItemLevel of the same armour / weapon type and quality in that bracket, else bracket + 5) with its two
# stat lines scaled by the item level ratio. Armour and weapon damage follow ItemLevel (DBC), so they scale by themselves.
# Plate stays at 40+ (worn from level 40). Appended last: earlier ids (in players' bags) stay.
ilvl_override = {}   # blank id -> ItemLevel
type_ilvl = {}       # (class, sub, quality, bracket) -> highest original ItemLevel
for b in blanks:
    _, base, inv, cls, sub, quality, bracket = b[:7]
    k = (cls, sub, quality, bracket)
    type_ilvl[k] = max(type_ilvl.get(k, 0), base_ilvl[base])
lowest = {}          # (inv, class, sub, quality) -> lowest bracket
for b in blanks:
    _, base, inv, cls, sub, quality, bracket = b[:7]
    g = (inv, cls, sub, quality)
    lowest[g] = min(lowest.get(g, 999), bracket)
level_scaled = 0
for g in sorted(lowest):
    inv, cls, sub, quality = g
    low = lowest[g]
    src = [b for b in blanks if b[2:6] == (inv, cls, sub, quality) and b[6] == low and b[0] not in ilvl_override]
    for bracket in range(BRACKET, low, BRACKET):
        if cls == 4 and sub == 4 and bracket < 40:
            continue
        target = type_ilvl.get((cls, sub, quality, bracket)) or bracket + 5
        for b in src:
            f = min(1.0, target / max(1, base_ilvl[b[1]]))
            main, sta = max(1, int(round(b[8] * f))), max(1, int(round(b[9] * f)))
            blanks.append((nid, b[1], inv, cls, sub, quality, bracket, b[7], main, sta))
            ilvl_override[nid] = target
            nid += 1
            level_scaled += 1
# Greens where a slot / type / bracket has none (m80, owner 2027-01-01: Borean Tundra quest rewards came out at item level 62):
# above 60 real greens come with random suffixes, which are no originals, so levels 61-90 had no green blanks at all and fell
# back to the 51-60 ones. Each is the blue blank of that slot and bracket one quality down, at the item level greens have there.
# Appended last: earlier ids stay.
GREEN_ILVL = {70: 114, 80: 182, 90: 429}   # real greens near the end of each bracket (required level 68, 80, 88)
have_green = {(b[2], b[3], b[4], b[6]) for b in blanks if b[5] == 2}
greens = 0
for b in list(blanks):
    bid, base, inv, cls, sub, quality, bracket, stat, main, sta = b
    if quality != 3 or (inv, cls, sub, bracket) in have_green:
        continue
    blue = ilvl_override.get(bid, base_ilvl[base])
    target = min(blue, GREEN_ILVL.get(bracket) or type_ilvl.get((cls, sub, 2, bracket)) or bracket + 5)
    f = target / max(1, blue) / QUALITY_SCALE[(2, 3)]
    blanks.append((nid, base, inv, cls, sub, 2, bracket, stat, max(1, int(round(main * f))), max(1, int(round(sta * f)))))
    ilvl_override[nid] = target
    nid += 1
    greens += 1
assert nid <= LAST_ID, 'too many blanks'

# Spell power for Intellect weapons (m79): what real caster weapons have, by quality, interpolated over item level. Read from
# one-handers and wands; staves have the same from Outland on, the classic ones are all over the place. The first real ones
# are worn at 20, so blanks of the lowest bracket get none; off-hand-only weapons get none, like real off-hands.
CASTER_INV = (13, 17, 21, 26)
caster = {}   # quality -> item level -> [(spell power, stat allocation)]
for r in q("SELECT InventoryType, Quality, ItemLevel, subclass, name, %s, %s FROM item_template WHERE entry < %d AND class = 2 AND "
           "Quality BETWEEN 2 AND 4 AND RequiredLevel BETWEEN 1 AND 90"
           % (stat_cols, ', '.join('stat_unk1_%d' % i for i in range(1, 11)), FIRST_ID)):
    inv, quality, ilvl, sub = (int(x) for x in r[:4])
    if inv not in (13, 21, 26) or (inv == 26 and sub != 19) or ' TEST ' in r[4] or 'Epic Fire' in r[4]:
        continue
    for i in range(10):
        if int(r[5 + 2 * i]) == SPELL_POWER and int(r[6 + 2 * i]) > 0:
            caster.setdefault(quality, {}).setdefault(ilvl, []).append((int(r[6 + 2 * i]), int(r[25 + i])))


for table in caster.values():   # a few odd items (hybrid weapons, unfinished ones) sit far below the curve: it only goes up
    top = 0
    for lv in sorted(table):
        mid_sp = statistics.median(v[0] for v in table[lv])
        if mid_sp < top:
            del table[lv]
        else:
            top = mid_sp


def spell_power(quality, ilvl):
    """(spell power, stat allocation) of a caster weapon; below the lowest real one it shrinks with the item level."""
    table = caster[quality]
    levels = sorted(table)
    mid = lambda lv, col: statistics.median(v[col] for v in table[lv])
    k = bisect.bisect_left(levels, ilvl)
    if k == 0:
        sp = mid(levels[0], 0) * min(1.0, ilvl / levels[0])
    elif k == len(levels):
        sp = mid(levels[-1], 0)
    else:
        a, b = levels[k - 1], levels[k]
        sp = mid(a, 0) + (mid(b, 0) - mid(a, 0)) * (ilvl - a) / (b - a)
    return max(1, int(round(sp))), int(mid(levels[min(k, len(levels) - 1)], 1))


spell = {}   # blank id -> (spell power, stat allocation)
for b in blanks:
    if b[3] == 2 and b[7] == INT and b[2] in CASTER_INV and b[6] > BRACKET:
        spell[b[0]] = spell_power(b[5], ilvl_override.get(b[0], base_ilvl[b[1]]))

sql = ['-- Generated by modules/mod_arpg/sql/tools/gen_blank_bases.py - typed blank bases (%d items). Idempotent.' % len(blanks),
       '-- Do not edit; change the generator and re-run it.',
       'CREATE TABLE IF NOT EXISTS `arpg_blank` (',
       '  `entry` INT UNSIGNED NOT NULL PRIMARY KEY,',
       '  `base_item` INT UNSIGNED NOT NULL,',
       '  `inventory_type` TINYINT UNSIGNED NOT NULL,',
       '  `item_class` TINYINT UNSIGNED NOT NULL,',
       '  `subclass` TINYINT UNSIGNED NOT NULL,',
       '  `quality` TINYINT UNSIGNED NOT NULL,',
       '  `bracket` TINYINT UNSIGNED NOT NULL COMMENT \'top RequiredLevel of its 10-level bracket\',',
       '  `main_stat` TINYINT UNSIGNED NOT NULL COMMENT \'ITEM_MOD_* (4 Str, 3 Agi, 5 Int)\',',
       '  `main_value` INT NOT NULL,',
       '  `stamina` INT NOT NULL',
       ') ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT=\'mod_arpg typed blank bases (BALANCE 8c)\';',
       'DELETE FROM `arpg_blank`;']
for i in range(0, len(blanks), 500):
    sql.append('INSERT INTO `arpg_blank` VALUES')
    sql.append(',\n'.join('(%d,%d,%d,%d,%d,%d,%d,%d,%d,%d)' % b for b in blanks[i:i + 500]) + ';')

stat_reset = ', '.join('t.`stat_type%d` = 0, t.`stat_value%d` = 0' % (i, i) for i in range(3, 11))
spell_reset = ', '.join('t.`spellid_%d` = 0, t.`spelltrigger_%d` = 0' % (i, i) for i in range(1, 6))
sql += ['DELETE FROM `item_template` WHERE `entry` BETWEEN %d AND %d;' % (FIRST_ID, LAST_ID),
        'DROP TEMPORARY TABLE IF EXISTS `arpg_tmp_it`;',
        'CREATE TEMPORARY TABLE `arpg_tmp_it` LIKE `item_template`;',
        'INSERT INTO `arpg_tmp_it` SELECT i.* FROM `item_template` i JOIN (SELECT DISTINCT `base_item` FROM `arpg_blank`) b '
        'ON b.`base_item` = i.`entry`;',
        'DROP TEMPORARY TABLE IF EXISTS `arpg_tmp_bl`;',
        'CREATE TEMPORARY TABLE `arpg_tmp_bl` LIKE `item_template`;']
# One copy per blank: the base row with the blank's id and its two stat lines; then everything else is cleared at once.
for b in blanks:
    nid, base, inv, cls, sub, quality, bracket, stat, main, sta = b
    sql.append('INSERT INTO `arpg_tmp_bl` SELECT * FROM `arpg_tmp_it` WHERE `entry` = %d;' % base)
    # Required level = the bracket's FIRST level (owner 2026-11-29: a level-4 priest got only cloaks - bracket 10 blanks
    # required up to level 10, so nothing below 10 was wearable). The stats stay those of the bracket's best item.
    ilvl = (', `ItemLevel` = %d' % ilvl_override[nid]) if nid in ilvl_override else ''
    sql.append('UPDATE `arpg_tmp_bl` SET `entry` = %d, `Quality` = %d, `RequiredLevel` = %d, `stat_type1` = %d, `stat_value1` = %d, '
               '`stat_type2` = 7, `stat_value2` = %d%s WHERE `entry` = %d;' % (nid, quality, max(1, bracket - BRACKET + 1), stat, main,
                                                                               sta, ilvl, base))
sql += ['UPDATE `arpg_tmp_bl` t SET %s, %s, t.`itemset` = 0, t.`RandomProperty` = 0, t.`RandomSuffix` = 0, '
        't.`ScalingStatDistribution` = 0, t.`ScalingStatValue` = 0, t.`description` = "%s";'
        % (stat_reset, spell_reset, DESCRIPTION),
        *('UPDATE `arpg_tmp_bl` SET `stat_type3` = %d, `stat_value3` = %d, `stat_unk1_3` = %d WHERE `entry` = %d;'
          % (SPELL_POWER, sp, alloc, bid) for bid, (sp, alloc) in sorted(spell.items())),
        'INSERT INTO `item_template` SELECT * FROM `arpg_tmp_bl`;',
        'DROP TEMPORARY TABLE `arpg_tmp_bl`;',
        'DROP TEMPORARY TABLE `arpg_tmp_it`;',
        '-- The client reads the copies from the server (Item + Item-sparse hotfixes).',
        'DELETE FROM `hotfix_data` WHERE `entry` BETWEEN %d AND %d AND `type` IN (1344507586, 2442913102);' % (FIRST_ID, LAST_ID),
        'INSERT INTO `hotfix_data` (`entry`, `type`, `hotfixDate`) SELECT `entry`, 1344507586, \'2026-11-29 22:30:00\' FROM `arpg_blank` '
        'UNION ALL SELECT `entry`, 2442913102, \'2026-11-29 22:30:00\' FROM `arpg_blank`;']
open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(sql) + '\n')
print('blanks=%d (groups=%d, down-scaled %d, level-scaled %d, greens %d) -> %s' % (len(blanks), len(best), scaled, level_scaled, greens, OUT))
