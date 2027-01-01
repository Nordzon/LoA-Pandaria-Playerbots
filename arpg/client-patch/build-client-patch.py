"""Builds the ARPG client patch: Data\\enUS\\wow-update-enUS-20000.MPQ for the unlocked client exe (Wow-64-all.exe, SPEC 5).

Contents (m2-affix-loot task 4.7):
  DBFilesClient\\SpellItemEnchantment.dbc = the server's extracted table + one display row per (stat, value):
      id = Arpg.Display.EnchantBase + statIndex * Arpg.Display.EnchantStride + value      (values 1 .. stride-1)
      text "+$k1 <Stat>" (Blizzard's own wording), type 5 (stat), amount = value
  + one display row per (effect, value in tenths of a percent): id = Arpg.Display.EffectBase + effect * 1000 + tenths,
      text e.g. "1.5% of damage dealt heals you", type 0 (display only)
  The server never loads these rows (stats come from Loot/AffixStats); it only writes their ids into display slots 9-12.
  Id rule and stat order must match modules/mod_arpg/src/Core/DisplayEnchant.{h,cpp}.

    py -I arpg/client-patch/build-client-patch.py            # build into %TEMP%\\arpg_mpq
    py -I arpg/client-patch/build-client-patch.py --install  # also copy into the client (client must be closed)
    py -I arpg/client-patch/build-client-patch.py --remove   # remove it from the client
"""
import collections, ctypes, json, os, re, shutil, struct, sys
from ctypes import wintypes

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
DLL = os.path.join(ROOT, 'arpg', 'tools', 'bin', 'StormLib', 'StormLib.dll')
SERVER_DBC = r'D:\WoWMoPProject\ServerData\data\dbc\SpellItemEnchantment.dbc'
CLIENT_DATA = r'D:\WoWMoPProject\MOP-5.4.8.18414-enUS-Repack\Data'
TARGET = os.path.join(CLIENT_DATA, 'enUS', 'wow-update-enUS-20000.MPQ')
OUT_DIR = os.path.join(os.environ['TEMP'], 'arpg_mpq')
CONF_FILES = [os.path.join(ROOT, 'build', 'bin', 'RelWithDebInfo', 'arpg.conf'),
              os.path.join(ROOT, 'modules', 'mod_arpg', 'conf', 'arpg.conf.dist')]

# Effect affix rows: id = Arpg.Display.EffectBase + effectIndex * 1000 + tenths of a percent (1..999), text below.
# ORDER = Core::Effect enum in modules/mod_arpg/src/Core/AffixEffects.h (index 1 = first entry). {v} = value in %.
EFFECTS = [
    ('leech_pct', '{v}% of physical damage dealt heals you'),
    ('heal_on_hit_pct', 'Heals {v}% of maximum health on hit'),
    ('dmg_vs_elite_pct', '+{v}% damage against elites and bosses'),
    ('weapon_dmg_pct', '+{v}% weapon damage'),
    ('spell_power_pct', '+{v}% spell power'),
    ('crushing_blow_pct', '{v}% chance of Crushing Blow'),
    ('power_on_hit_pct', 'Restores {v}% power on hit'),
    ('power_leech_pct', '{v}% of damage dealt restores mana'),
    ('proc_fire_nova', '{v}% chance on hit to cast Fire Nova'),
    ('proc_chain_light', '{v}% chance on hit to cast Chain Lightning'),
    ('proc_frost_nova', '{v}% chance on hit to cast Frost Nova'),
    ('proc_poison', '{v}% chance on hit to poison the target'),
    ('proc_bleed', '{v}% chance on hit to cause Open Wounds'),
    ('dr_vs_elite_pct', '-{v}% damage taken from elites and bosses'),
    ('thorns_pct', 'Attackers take {v}% of the melee damage they deal'),
    ('armor_pct', '+{v}% armor'),
    ('regen_pct', 'Regenerates {v}% of maximum health every 5 sec'),
    ('phoenix_heal_pct', 'Cheat death: heals {v}% of maximum health (2 min cooldown)'),
    ('combat_absorb_pct', 'Entering combat: absorbs damage equal to {v}% of maximum health'),
    ('proc_struck_chain', '{v}% chance when struck to cast Chain Lightning'),
    ('cc_reduction_pct', '-{v}% stun, fear and root duration'),
    ('snare_reduction_pct', '-{v}% snare duration'),
    ('move_speed_pct', '+{v}% movement speed'),
    ('cast_speed_pct', '+{v}% casting speed'),
    ('cooldown_rate_pct', '-{v}% ability cooldowns'),
    ('overheal_to_dmg_pct', '{v}% of overhealing damages your target'),
    ('heal_to_dmg_pct', '{v}% of healing done also damages your target'),
    ('atonement_pct', '{v}% of damage dealt heals the most injured ally'),
    ('martyr_dmg_pct', '+{v}% damage while below 50% health'),
    ('gold_find_pct', '+{v}% gold from monsters'),
    ('magic_find_pct', '+{v}% chance for better magic items'),
    ('xp_pct', '+{v}% experience'),
    ('skillup_pct', '+{v}% profession skill-up chance'),
    ('pet_range_pct', '+{v}% loot pet range'),
    ('prismatic_socket', 'Socketed'),
    # caster / healer power (2026-11-28), appended in Core::Effect order
    ('spell_leech_pct', '{v}% of spell damage dealt heals you'),
    ('steady_pct', '-{v}% spell pushback, less damage per extra attacker'),
    ('heal_shield_pct', 'Healing yourself also shields you for {v}% of the heal'),
    ('heal_proc_fire', '{v}% chance when you heal to burn your target'),
    ('heal_proc_frost', '{v}% chance when you heal to freeze your target'),
    ('heal_proc_nature', '{v}% chance when you heal to shock your target'),
    ('heal_proc_holy', '{v}% chance when you heal to smite your target'),
    ('heal_nova_fire', '{v}% chance when you heal to burn all nearby enemies'),
    ('heal_nova_frost', '{v}% chance when you heal to chill all nearby enemies'),
    ('heal_nova_nature', '{v}% chance when you heal to shock all nearby enemies'),
    ('heal_nova_holy', '{v}% chance when you heal to smite all nearby enemies'),
    # m17-vows Zealot (Vow only, no affix) - keeps the indexes below in Core::Effect order
    ('ally_atonement_pct', '{v}% of damage dealt heals the most injured other group member'),
    # m24-exotic-crafting (2026-12-10): procs on your own damage-over-time ticks
    ('dot_proc_nova', '{v}% chance when your periodic damage ticks to blast nearby enemies with shadow'),
    ('dot_proc_chain', '{v}% chance when your periodic damage ticks to cast a chain of shadow'),
    ('dot_proc_spread', '{v}% chance when your periodic damage ticks to spread it to a nearby enemy'),
    # m41-damage-wards (2026-12-23)
    ('phys_dr_pct', '-{v}% physical damage taken'),
    ('magic_dr_pct', '-{v}% magic damage taken'),
    # m69-malefic (2026-12-28)
    ('spell_dmg_pct', '+{v}% spell damage and healing'),
]
EFFECT_ROWS_PER = 1000

# (display name, core ITEM_MOD id) in DisplayStat order (Core/DisplayEnchant.h)
STATS = [('Strength', 4), ('Agility', 3), ('Intellect', 5), ('Spirit', 6), ('Stamina', 7), ('Critical Strike', 32),
         ('Haste', 36), ('Hit', 31), ('Expertise', 37), ('Mastery', 49), ('Dodge', 13), ('Parry', 14),
         ('Spell Power', 45)]   # m74: the last stat owns LAST_STRIDES blocks (SpellPowerStrides in Core/DisplayEnchant.h)
LAST_STRIDES = 4


def conf_int(key, default):
    for path in CONF_FILES:
        if os.path.exists(path):
            m = re.search(rf'^\s*{re.escape(key)}\s*=\s*"?(\d+)"?', open(path, encoding='utf-8', errors='replace').read(), re.M)
            if m:
                return int(m.group(1))
    return default


def fmt_tenths(t):
    return f'{t // 10}' if t % 10 == 0 else f'{t // 10}.{t % 10}'


def build_dbc(path_out, base, stride, effect_base, unique_rows=()):
    d = open(SERVER_DBC, 'rb').read()
    magic, n, fields, rsz, ssz = struct.unpack('<4s4i', d[:20])
    assert magic == b'WDBC' and fields == 26 and rsz == 104, 'unexpected SpellItemEnchantment layout'
    recs = d[20:20 + n * rsz]
    strings = bytearray(d[20 + n * rsz:20 + n * rsz + ssz])
    max_id = max(struct.unpack_from('<I', recs, i * rsz)[0] for i in range(n))
    assert base > max_id, f'Arpg.Display.EnchantBase {base} must be above the highest Blizzard id {max_id}'
    rows = bytearray()
    count = 0
    for s, (name, item_mod) in enumerate(STATS):
        text_off = len(strings)
        strings += f'+$k1 {name}'.encode() + b'\0'                      # one shared string per stat
        for value in range(1, stride * (LAST_STRIDES if s == len(STATS) - 1 else 1)):
            rid = base + s * stride + value
            # niiiiiiiiiisiiiiiiiixixfff: id, charges, type[3], amount[3], spellid[3], desc, aura, flags, gem, cond,
            # skill, skillval, reqlevel, maxlevel, unk20, scalinglevel, unk22, scalingpoints[3]
            rows += struct.pack('<11I', rid, 0, 5, 0, 0, value, 0, 0, item_mod, 0, 0)
            rows += struct.pack('<I', text_off)
            rows += struct.pack('<11i', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
            rows += struct.pack('<3f', 0, 0, 0)
            count += 1
    assert effect_base >= base + (len(STATS) - 1 + LAST_STRIDES) * stride, 'Arpg.Display.EffectBase overlaps the stat rows'
    for idx, (name, text) in enumerate(EFFECTS, start=1):
        # value 0 (m24): the exotic gem's own text before it is socketed ("Exotic: Chance on hit to cast Fire Nova")
        values = [0] if name == 'prismatic_socket' else range(0, EFFECT_ROWS_PER)
        for t in values:
            rid = effect_base + idx * EFFECT_ROWS_PER + t
            if t == 0 and name != 'prismatic_socket':
                line = 'Exotic: ' + re.sub(r'\{v\}% chance', 'Chance', text).replace('{v}', 'X')
            else:
                line = text.replace('{v}', fmt_tenths(t))
            # type 0 = display only (the server applies the effect); amount 0
            rows += struct.pack('<11I', rid, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
            rows += struct.pack('<I', len(strings))
            strings += line.encode() + b'\0'
            rows += struct.pack('<11i', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
            rows += struct.pack('<3f', 0, 0, 0)
            count += 1
    for rid, line in unique_rows:
        rows += struct.pack('<11I', rid, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)   # type 0: display only
        rows += struct.pack('<I', len(strings))
        strings += line.encode() + b'\0'
        rows += struct.pack('<11i', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
        rows += struct.pack('<3f', 0, 0, 0)
        count += 1
    out = struct.pack('<4s4i', b'WDBC', n + count, fields, rsz, len(strings)) + recs + bytes(rows) + bytes(strings)
    open(path_out, 'wb').write(out)
    return count


SERVER_SUFFIX_DBC = r'D:\WoWMoPProject\ServerData\data\dbc\ItemRandomSuffix.dbc'
# Random-suffix rows (task 4.10): an item whose random-suffix id is -(base + affix id) shows all five enchant slots 8-12
# (confirmed in game 2026-11-22) and gets the suffix in its name. One row per affix; prefix affixes get an "of" form.
# The rows carry no enchants (the item's slots hold our display rows). Base = Arpg.Display.SuffixBase (30000).
PREFIX_TAILS = {
    'Deadly': 'of Deadliness', 'Swift': 'of Swiftness', 'Masterful': 'of Mastery', 'Precise': 'of Precision',
    'Keen': 'of Keenness', 'Vampiric': 'of the Vampire', 'Thirsty': 'of Thirst', "Slayer's": 'of Slaying',
    'Blazing': 'of Flames', 'Shocking': 'of Shock', 'Freezing': 'of Frost', 'Cruel': 'of Cruelty', 'Malefic': 'of Malice', 'Socketed': 'of Sockets',
    'Venomous': 'of Venom', 'Siphoning': 'of Siphoning', "Fanatic's": 'of Fanaticism', 'Arcing': 'of Arcing', 'Lucky': 'of Luck',
    "Champion's": 'of the Champion', 'Radiant': 'of Radiance', 'Zealous': 'of Zeal',
    'Blighted': 'of Blight',   # m24 DoT procs (Withering -> 'of Withering' by default)
}
PROBE_SUFFIX = (30001 - 30000, 'of the ARPG Probe')   # kept for .arpg test suffixprobe (affix id 1 = Deadly overrides it)


def db_rows(sql):
    import subprocess
    mysql = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
    cnf = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
    out = subprocess.run([mysql, '--defaults-extra-file=' + cnf, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, check=True).stdout
    return [line.split('\t') for line in out.splitlines() if line.strip()]


ROMAN = ['', 'I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII']


def unique_power_rows(unique_base):
    """[(id, text)] one display row per Unique power, tier and roll combination (task m3 3.6).
    id = base + power*1000 + tier*100 + combo, combo = (trigger - lowest trigger) * magnitudeSteps + magnitude step (5%).
    Must match Loot/Uniques.cpp MakeUnique. The best combination ends in " - Perfect"."""
    powers = {int(r[0]): (int(r[1]), r[2]) for r in db_rows('SELECT id, `trigger`, text FROM arpg_unique_power')}
    rows = []
    for r in db_rows('SELECT power_id, tier, trigger_min, trigger_max, magnitude_min, magnitude_max FROM arpg_unique_power_tier'):
        pid, tier, tmin, tmax, mmin, mmax = map(int, r)
        if pid not in powers:
            continue
        trig, text = powers[pid]
        lo, hi = min(tmin, tmax), max(tmin, tmax)
        mags = list(range(mmin, mmax + 1, 5))
        best_t = lo if trig == 3 else hi           # every Nth hit: lower N is better
        for ti, t in enumerate(range(lo, hi + 1)):
            for mi, m in enumerate(mags):
                combo = ti * len(mags) + mi
                assert combo < 100, f'power {pid} tier {tier}: too many roll combinations'
                line = text.replace('{c}', str(t)).replace('{m}', str(m)).replace('{t}', ROMAN[tier])
                if t == best_t and m == mags[-1] and (lo != hi or len(mags) > 1):
                    line += ' - Perfect'
                rows.append((unique_base + pid * 1000 + tier * 100 + combo, line))
    return rows


def suffix_rows(base):
    """[(id, name, internal)] from arpg_affix in the world DB."""
    import subprocess
    mysql = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
    cnf = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
    out = subprocess.run([mysql, '--defaults-extra-file=' + cnf, '-D', 'world', '-B', '-N', '-e',
                          'SELECT id, name, kind FROM arpg_affix ORDER BY id'], capture_output=True, text=True, check=True).stdout
    rows = []
    for line in out.splitlines():
        aid, name, kind = line.split('\t')
        tail = name if kind == 'suffix' else PREFIX_TAILS.get(name, 'of ' + name)
        rows.append((base + int(aid), tail, 'ARPG' + re.sub(r'[^A-Za-z]', '', name)))
    # Unique names (until the Item-sparse patch, m6): "<base item> - <Unique name>"
    for r in db_rows('SELECT id, name FROM arpg_unique ORDER BY id'):
        rows.append((base + 1000 + int(r[0]), '- ' + r[1], 'ARPGUnique' + r[0]))
    return rows


def build_suffix_dbc(path_out, suffix_rows_list):
    src = SERVER_SUFFIX_DBC + '.blizzard' if os.path.exists(SERVER_SUFFIX_DBC + '.blizzard') else SERVER_SUFFIX_DBC
    build_suffix_dbc_from(src, path_out, suffix_rows_list)


def build_suffix_dbc_from(src, path_out, suffix_rows_list):
    d = open(src, 'rb').read()
    magic, n, fields, rsz, ssz = struct.unpack('<4s4i', d[:20])
    assert magic == b'WDBC' and fields == 13 and rsz == 52, 'unexpected ItemRandomSuffix layout'
    recs = d[20:20 + n * rsz]
    strings = bytearray(d[20 + n * rsz:20 + n * rsz + ssz])
    rows = bytearray()
    for rid, name, internal in suffix_rows_list:
        name_off = len(strings); strings += name.encode() + b'\0'
        int_off = len(strings); strings += internal.encode() + b'\0'
        rows += struct.pack('<13I', rid, name_off, int_off, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    out = struct.pack('<4s4i', b'WDBC', n + len(suffix_rows_list), fields, rsz, len(strings)) + recs + bytes(rows) + bytes(strings)
    open(path_out, 'wb').write(out)


def build_charbaseinfo(path_out):
    """CharBaseInfo.dbc for the client (m6-any-race-class): one row per race x class pair from charbaseinfo_rows.csv
    (written by modules/mod_arpg/sql/tools/gen_any_race_class.py). Layout as the stock file: uint32 id, uint8 race,
    uint8 class, 2 bytes padding (3 fields, 8 bytes per record, empty string block)."""
    csv = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'charbaseinfo_rows.csv')
    pairs = []
    for line in open(csv, encoding='utf-8').read().splitlines()[1:]:
        if line.strip():
            r, c = line.split(',')
            pairs.append((int(r), int(c)))
    recs = b''.join(struct.pack('<IBBH', i, r, c, 0) for i, (r, c) in enumerate(pairs))
    open(path_out, 'wb').write(struct.pack('<4s4i', b'WDBC', len(pairs), 3, 8, 1) + recs + b'\0')
    return len(pairs)


SERVER_SPELL_DBC = r'D:\WoWMoPProject\ServerData\data\dbc\Spell.dbc'   # Blizzard's, never patched (the server ignores texts)


def potion_descriptions():
    """{spell id: tooltip text} for the ARPG potions (arpg_potion): the item's "Use:" line is the spell description, which
    still said the stock flat amount (owner 2026-11-27)."""
    text = {
        0: 'Restores %d%% of your maximum health. Shares a 10 sec cooldown with other potions.',
        1: 'Restores %d%% of your maximum mana (energy users half of that, rage users rage). Shares a 10 sec cooldown with other potions.',
        2: 'Restores %d%% of your maximum health and mana. Shares a 10 sec cooldown with other potions.',
        3: 'Restores %d%% of your maximum health and mana over 15 sec. Out of combat only; entering combat stops it. No cooldown.',
    }
    out = {}
    for spell, kind, pct in db_rows('SELECT i.spellid_1, p.kind, p.pct FROM arpg_potion p JOIN item_template i ON i.entry = p.item_id '
                                    'WHERE i.spellid_1 > 0'):
        out[int(spell)] = text.get(int(kind), text[0]) % int(pct)
    return out


POTION_ADDON_DATA = os.path.join(ROOT, 'arpg', 'addons', 'ArpgUI', 'PotionData.lua')


def write_potion_addon_data():
    """ArpgUI's PotionData.lua: {item id = "Use:" text} for the ARPG potions, from arpg_potion (generated, don't edit)."""
    text = {
        0: 'Restores %d%% of your maximum health. Shares a 10 sec cooldown with other potions.',
        1: 'Restores %d%% of your maximum mana (energy users half of that, rage users rage). Shares a 10 sec cooldown with other potions.',
        2: 'Restores %d%% of your maximum health and mana. Shares a 10 sec cooldown with other potions.',
        3: 'Restores %d%% of your maximum health and mana over 15 sec. Out of combat only; entering combat stops it. No cooldown.',
    }
    rows = db_rows('SELECT p.item_id, p.kind, p.pct FROM arpg_potion p ORDER BY p.item_id')
    lines = ['-- Generated by arpg/client-patch/build-client-patch.py from world.arpg_potion. Do not edit.', 'ArpgPotionText = {']
    for item, kind, pct in rows:
        lines.append('  [%d] = "Use: %s",' % (int(item), text.get(int(kind), text[0]) % int(pct)))
    lines.append('}')
    open(POTION_ADDON_DATA, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    print(f'  + ArpgUI PotionData.lua: {len(rows)} potion tooltips')


AFFIX_ADDON_DATA = os.path.join(ROOT, 'arpg', 'addons', 'ArpgUI', 'AffixText.lua')


def write_map_area_data():
    """ArpgUI MapAreas.lua: zone (area) id -> world map area id, from WorldMapArea.dbc. UniqueAlert sets its TomTom arrow on
    the monster's zone map (the server sends the zone with the map coordinates)."""
    d, n, f, sz = read_dbc('WorldMapArea.dbc')
    zones = {}
    for i in range(n):
        row = struct.unpack_from('<%dI' % f, d, 20 + i * sz)
        if row[2] and row[2] not in zones:   # field 2 = area id (0 = continents)
            zones[row[2]] = row[0]
    out = os.path.join(ROOT, 'arpg', 'addons', 'ArpgUI', 'MapAreas.lua')
    lines = ['-- GENERATED by arpg/client-patch/build-client-patch.py from WorldMapArea.dbc - do not edit by hand.',
             '-- zone (area) id -> world map area id (SetMapByID / TomTom map), for UniqueAlert.lua.', 'ArpgMapAreaByZone = {']
    lines += ['    [%d] = %d,' % (z, zones[z]) for z in sorted(zones)]
    lines.append('}')
    open(out, 'w', encoding='utf-8', newline=chr(10)).write(chr(10).join(lines) + chr(10))
    return len(zones)


def write_zone_level_addon_data():
    """ArpgUI ZoneLevels.lua (m16-map-zone-levels): our zone ranges (arpg_zone_level, the table world scaling and the loot
    ceiling read) keyed by the world map's file name (UpdateMapHighlight returns it on hover), plus label spots on each
    continent map: zone centre from WorldMapArea bounds, projected onto the continent row of the same map. Zones drawn on
    another map's continent (DisplayMapID set: Eversong, Azuremyst, ...) get no label (their coordinates are in another
    space) but keep the hover text."""
    levels = {int(z): (int(lo), int(hi)) for z, lo, hi in db_rows('SELECT zone_id, min_level, max_level FROM arpg_zone_level')}
    uncapped = set(conf_id_list('Arpg.Scale.UncappedZones', [5840]))
    cap_above = conf_int('Arpg.Scale.ZoneCapAbove', 15)
    d, n, f, sz = read_dbc('WorldMapArea.dbc')
    strs = d[20 + n * sz:]
    rows = []
    for i in range(n):
        r = struct.unpack_from('<4I4f6I', d, 20 + i * sz)   # id, map, area, name, left, right, top, bottom, display, floor, parent, flags, min, max
        rows.append((r[0], r[1], r[2], strs[r[3]:strs.index(b'\0', r[3])].decode()) + r[4:])
    continents = {}
    for row in rows:
        if row[2] == 0 and row[1] not in continents:
            continents[row[1]] = row
    zones, labels = {}, collections.defaultdict(list)
    for row in rows:
        wid, mapid, area, name, left, right, top, bottom, display, _floor, parent, flags = row[:12]
        if area == 0 or area not in levels:
            continue
        lo, hi = levels[area]
        if area in uncapped:
            hi = 0
        zones.setdefault(name, (lo, hi))
        cont = continents.get(mapid)
        if cont and display == 0xFFFFFFFF and parent == 0 and flags == 0 and all(name != z[0] for z in labels[cont[0]]):
            cl, cr, ct, cb = cont[4:8]
            x = (cl - (left + right) / 2) / (cl - cr)
            y = (ct - (top + bottom) / 2) / (ct - cb)
            if 0 < x < 1 and 0 < y < 1:
                labels[cont[0]].append((name, x, y))
    out = os.path.join(ROOT, 'arpg', 'addons', 'ArpgUI', 'ZoneLevelData.lua')
    lines = ['-- GENERATED by arpg/client-patch/build-client-patch.py (--addon-data) from arpg_zone_level + WorldMapArea.dbc - do not edit.',
             '-- zones[map file name] = {min, max} (max 0 = no cap: monsters scale to any level); labels[continent map id] = {file, x, y}.',
             'ArpgZoneLevelData = {', '    capAbove = %d,' % cap_above, '    zones = {']
    lines += ['        ["%s"] = {%d, %d},' % (z, *zones[z]) for z in sorted(zones)]
    lines += ['    },', '    labels = {']
    for c in sorted(labels):
        lines.append('        [%d] = {' % c)
        lines += ['            {"%s", %.4f, %.4f},' % l for l in sorted(labels[c])]
        lines.append('        },')
    lines += ['    },', '}']
    open(out, 'w', encoding='utf-8', newline=chr(10)).write(chr(10).join(lines) + chr(10))
    return len(zones), sum(len(v) for v in labels.values())


def write_affix_addon_data():
    """ArpgUI's AffixText.lua: stat names (DisplayStat order, 0-based) and effect texts (Core::Effect order, 1-based) - the
    same texts as the client patch rows, for the corpse-loot preview lines (LootTooltip.lua)."""
    lines = ['-- Generated by arpg/client-patch/build-client-patch.py (STATS / EFFECTS). Do not edit.', 'ArpgStatNames = {']
    lines += ['  [%d] = "%s",' % (i, name) for i, (name, _) in enumerate(STATS)]
    lines += ['}', 'ArpgEffectTexts = {']
    lines += ['  [%d] = "%s",' % (i, text.replace('"', '\\"')) for i, (_, text) in enumerate(EFFECTS, start=1)]
    lines.append('}')
    open(AFFIX_ADDON_DATA, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    print(f'  + ArpgUI AffixText.lua: {len(STATS)} stats, {len(EFFECTS)} effects')


def build_spell_descriptions(path_out):
    """Client Spell.dbc with new description strings (field 3) for some spells: the new strings are appended to the string
    block and the records point at them; every other byte stays Blizzard's."""
    texts = potion_descriptions()
    d = open(SERVER_SPELL_DBC, 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    recs = bytearray(d[20:20 + n * sz])
    strings = bytearray(d[20 + n * sz:])
    done = 0
    for i in range(n):
        sid = struct.unpack_from('<I', recs, i * sz)[0]
        if sid in texts:
            off = len(strings)
            strings += texts[sid].encode('utf-8') + b'\0'
            struct.pack_into('<I', recs, i * sz + 3 * 4, off)
            done += 1
    open(path_out, 'wb').write(struct.pack('<4s4I', magic, n, f, sz, len(strings)) + bytes(recs) + bytes(strings))
    return done


# m6-any-weapon-skills: class spells take any melee weapon in any hand. SAME RULE as
# modules/mod_arpg/src/Core/WeaponReq.cpp (WidenWeaponRequirement); the server prints its count on startup / .arpg reload
# ("weapon skills: widened=N mainhand=M") and this prints the client's - they must match.
CLASS_FAMILIES = {3, 4, 5, 6, 7, 8, 9, 10, 11, 15, 53}
MELEE_MASK = sum(1 << b for b in (0, 1, 4, 5, 6, 7, 8, 10, 13, 15, 17))
SERVER_DBC_DIR = os.path.dirname(SERVER_DBC)
REQ_OFFHAND = 0x01000000
ATTR0_RANGED = 0x00000002   # SpellMisc Attributes: ranged attack (the client then wants a ranged weapon)
RANGED_MASK = sum(1 << b for b in (2, 3, 16, 18))   # bows, guns, thrown, crossbows (m17 Gunslinger)


def widen_weapon_requirement(family, item_class, sub_mask, inv_mask):
    """-> (sub_mask, inv_mask) or None when unchanged."""
    if family not in CLASS_FAMILIES or item_class != 2:
        return None
    any_sub = sub_mask in (0, -1)
    if not any_sub and not (sub_mask & MELEE_MASK):
        return None
    new_sub = sub_mask if any_sub else sub_mask | MELEE_MASK
    if new_sub == sub_mask and inv_mask == 0:
        return None
    return new_sub, 0


def conf_id_list(key, default):
    for path in CONF_FILES:
        if os.path.exists(path):
            m = re.search(rf'^\s*{re.escape(key)}\s*=\s*"?([0-9 ,]*)"?\s*$', open(path, encoding='utf-8', errors='replace').read(), re.M)
            if m:
                return [int(x) for x in re.split(r'[ ,]+', m.group(1).strip()) if x]
    return default


def read_dbc(name):
    d = open(os.path.join(SERVER_DBC_DIR, name), 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    assert magic == b'WDBC' and sz == f * 4, f'unexpected {name} layout'
    return d, n, f, sz


def build_gather_locks(path_out):
    """Lock.dbc with no skill requirement on herb / ore / fishing locks (owner 2026-11-28: gather anywhere). The client then
    lets you try any node; the server keeps the real requirement (its own Lock.dbc): below it a gather gives no loot but a
    skill-up (mod_arpg Character/Gathering, Arpg.Gather.AnySkill). Fields: ID, Type[8], Index[8], Skill[8], Action[8]."""
    if not conf_int('Arpg.Gather.AnySkill', 1):
        return 0
    d, n, f, sz = read_dbc('Lock.dbc')
    out = bytearray(d)
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        row = list(struct.unpack_from('<%dI' % f, out, off))
        for j in range(8):
            if row[1 + j] == 2 and row[9 + j] in (2, 3, 19) and row[17 + j] > 0:   # LOCK_KEY_SKILL, herb / mining / fishing
                row[17 + j] = 0
                changed += 1
        struct.pack_into('<%dI' % f, out, off, *row)
    open(path_out, 'wb').write(out)
    return changed


def build_no_tools(path_out):
    """SpellTotems.dbc without the tool (hammer, ...) on every recipe of the professions in Arpg.Profession.NoToolSkills
    (m75, owner 2026-12-30: no tools for any crafting profession). Only the client asks for tools; the server never checks
    TotemCategory. A row also used by a spell outside those professions stays. Fields: ID, TotemCategory[2], Totem[2]."""
    skills = set(conf_id_list('Arpg.Profession.NoToolSkills', [164, 171, 202, 333, 755, 773]))
    d, n, f, sz = read_dbc('SkillLineAbility.dbc')
    recipes = {r[2] for r in (struct.unpack_from('<%dI' % f, d, 20 + i * sz) for i in range(n)) if r[1] in skills}
    d, n, f, sz = read_dbc('Spell.dbc')
    users = {}
    for i in range(n):
        r = struct.unpack_from('<%dI' % f, d, 20 + i * sz)
        if r[22]:                                   # SpellTotemsId
            users.setdefault(r[22], set()).add(r[0])
    d, n, f, sz = read_dbc('SpellTotems.dbc')
    out, changed = bytearray(d), 0
    for i in range(n):
        off = 20 + i * sz
        r = struct.unpack_from('<%dI' % f, out, off)
        if (r[1] or r[2]) and r[0] in users and users[r[0]] <= recipes:
            struct.pack_into('<2I', out, off + 4, 0, 0)
            changed += 1
    open(path_out, 'wb').write(out)
    return changed


def build_weapon_skills(eq_out, misc_out):
    """Client SpellEquippedItems.dbc (widened rows) and SpellMisc.dbc (REQ_OFFHAND cleared for MainHandSpells).
    Only those fields change; every other byte stays Blizzard's. Returns (widened spells, main-hand spells)."""
    if conf_int('Arpg.AnyWeapon.Skills', 1) == 0:
        return None
    spell, sn, sf, ssz_ = read_dbc('Spell.dbc')
    eq, en, ef, esz = read_dbc('SpellEquippedItems.dbc')
    co, cn, cf, csz = read_dbc('SpellClassOptions.dbc')
    misc, mn, mf, msz = read_dbc('SpellMisc.dbc')
    rec = lambda d, i, sz, f: struct.unpack_from(f'<{f}i', d, 20 + i * sz)
    eq_index = {rec(eq, i, esz, ef)[0]: i for i in range(en)}
    family = {r[0]: r[6] for r in (rec(co, i, csz, cf) for i in range(cn))}
    misc_index = {rec(misc, i, msz, mf)[0]: i for i in range(mn)}
    eq_new, misc_new = bytearray(eq), bytearray(misc)
    widened, main_hand, row_users = set(), set(), {}
    want_main = set(conf_id_list('Arpg.AnyWeapon.MainHandSpells', [1329, 60103, 100130]))
    # m78 shield rogue: Shiv needs no off-hand weapon on the client; the server keeps the rule and lets a shield rogue through.
    if conf_int('Arpg.Rogue.ShieldEnabled', 1) and conf_int('Arpg.Rogue.ShieldShiv', 1):
        want_main.add(5938)
    gunslinger = conf_int('Arpg.Vow.Gunslinger', 1) != 0
    for i in range(sn):
        s = rec(spell, i, ssz_, sf)
        sid, co_id, eq_id, misc_id = s[0], s[14], s[16], s[24]
        if eq_id in eq_index:
            row_users.setdefault(eq_id, []).append(sid)
            r = rec(eq, eq_index[eq_id], esz, ef)
            w = widen_weapon_requirement(family.get(co_id, 0), r[3], r[5], r[4])
            # m17-vows Gunslinger: Hunter abilities that need a bow / gun / crossbow also take a melee weapon on the client;
            # the server allows it only with the Vow (ArpgHooks::WeaponFitsSpell). Auto Shot (75) stays ranged-only.
            # A widened mask is not enough: the client still wants a ranged weapon for these and refused an axe ("Must have
            # a Axe equipped", owner 2026-12-04), so the client gets no weapon requirement at all (item class -1) and the
            # server decides (its own SpellEquippedItems + the Vow; without it: "Must have a Bow equipped").
            if not w and gunslinger and family.get(co_id, 0) == 9 and r[3] == 2 and sid != 75 and (r[5] & RANGED_MASK)                     and not (r[5] & MELEE_MASK):
                off = 20 + eq_index[eq_id] * esz
                struct.pack_into('<i', eq_new, off + 3 * 4, -1)    # item class (field 3): any
                struct.pack_into('<i', eq_new, off + 4 * 4, 0)
                struct.pack_into('<i', eq_new, off + 5 * 4, 0)
                widened.add(sid)
                # Then it said "Must have the proper item equipped": SPELL_ATTR0_RANGED (0x2) makes the client want a ranged
                # weapon too. Cleared on the client only; the server keeps it (ranged attack, Gunslinger damage mirror).
                if misc_id in misc_index:
                    moff = 20 + misc_index[misc_id] * msz + 3 * 4          # Attributes (field 3)
                    a0 = struct.unpack_from('<I', misc_new, moff)[0]
                    if a0 & ATTR0_RANGED:
                        struct.pack_into('<I', misc_new, moff, a0 & ~ATTR0_RANGED)
            if w:
                off = 20 + eq_index[eq_id] * esz
                struct.pack_into('<i', eq_new, off + 4 * 4, w[1])   # inventory type mask (field 4)
                struct.pack_into('<i', eq_new, off + 5 * 4, w[0])   # subclass mask (field 5)
                widened.add(sid)
        if sid in want_main and misc_id in misc_index:
            off = 20 + misc_index[misc_id] * msz + 6 * 4            # AttributesEx3 (field 6)
            a3 = struct.unpack_from('<I', misc_new, off)[0]
            if a3 & REQ_OFFHAND:
                struct.pack_into('<I', misc_new, off, a3 & ~REQ_OFFHAND)
                main_hand.add(sid)
    shared = [(k, v) for k, v in row_users.items() if len(v) > 1 and any(x in widened for x in v) and not all(x in widened for x in v)]
    if shared:
        print(f'  ! {len(shared)} SpellEquippedItems rows shared with non-class spells (those spells widen on the client too): {shared[:5]}')
    open(eq_out, 'wb').write(bytes(eq_new))
    open(misc_out, 'wb').write(bytes(misc_new))
    return len(widened), len(main_hand)


ATTR0_OUTDOORS_ONLY = 0x00008000


ATTR0_CANT_USED_IN_COMBAT = 0x10000000


def build_combat_mounts(files):
    """m82-combat-mounts: every mount spell (aura 78) loses SPELL_ATTR0_CANT_USED_IN_COMBAT on the client, as the server does
    (Character/IndoorMounts, Arpg.Mount.InCombat), so the button is not greyed out in combat. The server keeps the exceptions
    (flying mounts in dungeons, battlegrounds)."""
    if not conf_int('Arpg.Mount.InCombat', 1):
        return 0
    eff, en, ef, esz = read_dbc('SpellEffect.dbc')
    ids = set()
    for i in range(en):
        e = struct.unpack_from(f'<{ef}i', eff, 20 + i * esz)
        if e[2] == 6 and e[4] == 78:   # APPLY_AURA, SPELL_AURA_MOUNTED
            ids.add(e[ef - 3])
    spell, sn, sf, ssz_ = read_dbc('Spell.dbc')
    misc_ids = set()
    for i in range(sn):
        s = struct.unpack_from(f'<{sf}i', spell, 20 + i * ssz_)
        if s[0] in ids:
            misc_ids.add(s[24])
    src = files.get(b'DBFilesClient\\SpellMisc.dbc', os.path.join(SERVER_DBC_DIR, 'SpellMisc.dbc'))
    d = bytearray(open(src, 'rb').read())
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        if struct.unpack_from('<i', d, off)[0] in misc_ids:
            a0 = struct.unpack_from('<I', d, off + 3 * 4)[0]
            if a0 & ATTR0_CANT_USED_IN_COMBAT:
                struct.pack_into('<I', d, off + 3 * 4, a0 & ~ATTR0_CANT_USED_IN_COMBAT)
                changed += 1
    out = os.path.join(OUT_DIR, 'SpellMisc.combatmounts.client.dbc')
    open(out, 'wb').write(bytes(d))
    files[b'DBFilesClient\\SpellMisc.dbc'] = out
    return changed


def build_indoor_mounts(files):
    """m37-indoor-mounts: ground-only mounts (world table arpg_indoor_mount) lose SPELL_ATTR0_OUTDOORS_ONLY on the client,
    as the server does (Character/IndoorMounts, Arpg.Mount.IndoorGround), so the client lets you mount in caves and
    instances. Flying mounts keep it. Works on whatever SpellMisc.dbc the patch already carries."""
    if not conf_int('Arpg.Mount.IndoorGround', 1):
        return 0
    ids = {int(r[0]) for r in db_rows('SELECT spell_id FROM arpg_indoor_mount')}
    spell, sn, sf, ssz_ = read_dbc('Spell.dbc')
    misc_ids = set()
    for i in range(sn):
        s = struct.unpack_from(f'<{sf}i', spell, 20 + i * ssz_)
        if s[0] in ids:
            misc_ids.add(s[24])
    src = files.get(b'DBFilesClient\\SpellMisc.dbc', os.path.join(SERVER_DBC_DIR, 'SpellMisc.dbc'))
    d = bytearray(open(src, 'rb').read())
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        if struct.unpack_from('<i', d, off)[0] in misc_ids:
            a0 = struct.unpack_from('<I', d, off + 3 * 4)[0]
            if a0 & ATTR0_OUTDOORS_ONLY:
                struct.pack_into('<I', d, off + 3 * 4, a0 & ~ATTR0_OUTDOORS_ONLY)
                changed += 1
    out = os.path.join(OUT_DIR, 'SpellMisc.mounts.client.dbc')
    open(out, 'wb').write(bytes(d))
    files[b'DBFilesClient\\SpellMisc.dbc'] = out
    return changed


def extract_from_mpq(mpq_name, inner, path_out):
    """Copies one plain (non-patch) file out of a client MPQ."""
    s = ctypes.WinDLL(DLL)
    s.SFileOpenArchive.argtypes = [ctypes.c_wchar_p, wintypes.DWORD, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p)]
    s.SFileOpenArchive.restype = wintypes.BOOL
    s.SFileOpenFileEx.argtypes = [ctypes.c_void_p, ctypes.c_char_p, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p)]
    s.SFileOpenFileEx.restype = wintypes.BOOL
    s.SFileGetFileSize.argtypes = [ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD)]
    s.SFileReadFile.argtypes = [ctypes.c_void_p, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
    s.SFileCloseFile.argtypes = [ctypes.c_void_p]
    s.SFileCloseArchive.argtypes = [ctypes.c_void_p]
    h, f = ctypes.c_void_p(), ctypes.c_void_p()
    if not s.SFileOpenArchive(os.path.join(CLIENT_DATA, mpq_name), 0, 0x100, ctypes.byref(h)):   # read-only
        raise SystemExit(f'cannot open {mpq_name}')
    try:
        if not s.SFileOpenFileEx(h, inner, 0, ctypes.byref(f)):
            raise SystemExit(f'{inner!r} not in {mpq_name}')
        n = s.SFileGetFileSize(f, None)
        buf, got = ctypes.create_string_buffer(n), wintypes.DWORD()
        s.SFileReadFile(f, buf, n, ctypes.byref(got), None)
        s.SFileCloseFile(f)
        open(path_out, 'wb').write(buf.raw[:got.value])
    finally:
        s.SFileCloseArchive(h)


# SoundEntries rows of the level-up sounds: LEVELUPSOUND (the glow on any unit) and LEVELUP (your own level-up fanfare).
LEVELUP_SOUNDS = (124, 888)
SOUND_VOLUME_FIELD = 23   # SoundEntries.dbc 5.4.8: float volume


def build_levelup_mute(files):
    """No level-up glow or sound (owner 2026-11-29: scaled monsters / corpses flash and ding when their level changes in
    view; "fine with silencing and removing the effect of my own levelups"). The glow model SPELLS\\LevelUp\\LevelUp.M2 is
    replaced by the client's own invisible model and the two level-up sounds get volume 0. Arpg.Client.MuteLevelUp 0 = off."""
    if not conf_int('Arpg.Client.MuteLevelUp', 1):
        return 0
    m2, skin = os.path.join(OUT_DIR, 'LevelUp.M2'), os.path.join(OUT_DIR, 'LevelUp00.skin')
    extract_from_mpq('model.MPQ', b'SPELLS\\Invisible.M2', m2)
    extract_from_mpq('model.MPQ', b'SPELLS\\Invisible00.skin', skin)
    files[b'SPELLS\\LevelUp\\LevelUp.M2'] = m2
    files[b'SPELLS\\LevelUp\\LevelUp00.skin'] = skin
    d, n, f, sz = read_dbc('SoundEntries.dbc')
    out = bytearray(d)
    muted = 0
    for i in range(n):
        off = 20 + i * sz
        if struct.unpack_from('<I', out, off)[0] in LEVELUP_SOUNDS:
            struct.pack_into('<f', out, off + SOUND_VOLUME_FIELD * 4, 0.0)
            muted += 1
    path = os.path.join(OUT_DIR, 'SoundEntries.client.dbc')
    open(path, 'wb').write(out)
    files[b'DBFilesClient\\SoundEntries.dbc'] = path
    return muted


def build_no_binding(files):
    """No soulbound (owner 2026-11-29): Item-sparse.db2 with Bonding 1-3 (pickup / equip / use) set to 0, except account-bound
    items - the same rule as mod_arpg Items/Binding (Arpg.Items.NoBinding). The tooltip line and the "will bind it to you"
    prompts come from this client file. Source: the server's extracted (fully patched) enUS copy."""
    if not conf_int('Arpg.Items.NoBinding', 1):
        return 0
    src = os.path.join(SERVER_DBC_DIR, 'enUS', 'Item-sparse.db2')
    d = bytearray(open(src, 'rb').read())
    magic, rc, fc, rs, ss, _, _, _, mn, mx, _, _ = struct.unpack('<4s11I', bytes(d[:48]))
    assert magic == b'WDB2' and rs == fc * 4, 'unexpected Item-sparse.db2 layout'
    off = 48 + ((mx - mn + 1) * 6 if mx else 0)
    assert off + rc * rs + ss == len(d), 'Item-sparse.db2 size mismatch'
    FLAGS, BONDING, ACCOUNT = 2, 99, 0x08000000   # field indices (DB2Structure ItemSparseEntry), ITEM_PROTO_FLAG_BIND_TO_ACCOUNT
    changed = 0
    for i in range(rc):
        o = off + i * rs
        b = struct.unpack_from('<I', d, o + BONDING * 4)[0]
        if b in (1, 2, 3) and not (struct.unpack_from('<I', d, o + FLAGS * 4)[0] & ACCOUNT):
            struct.pack_into('<I', d, o + BONDING * 4, 0)
            changed += 1
    path = os.path.join(OUT_DIR, 'Item-sparse.client.db2')
    open(path, 'wb').write(d)
    files[b'DBFilesClient\Item-sparse.db2'] = path
    return changed


VOW_SPELLS_JSON = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vow_spells.json')


def append_dbc_records(src_path, out_path, records, overrides=None):
    """Copies a WDBC file and appends whole records. records: [(row as uint32 list, {field index: text})]; texts are added
    to the string block. Ids already in the file are skipped (ids must be new and above the file's own ids).
    overrides: {existing id: {field index: text}} - new text for rows already in the file (m20b: Harvest Life tooltip)."""
    d = open(src_path, 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    recs = bytearray(d[20:20 + n * sz])
    strings = bytearray(d[20 + n * sz:])
    existing = {struct.unpack_from('<I', recs, i * sz)[0] for i in range(n)}
    for i in range(n):
        rid = struct.unpack_from('<I', recs, i * sz)[0]
        for idx, text in (overrides or {}).get(rid, {}).items():
            struct.pack_into('<I', recs, i * sz + idx * 4, len(strings))
            strings += text.encode('utf-8') + b'\0'
    added = 0
    # Sorted by id: the client looks DBC rows up by binary search, so a row out of order makes every later id resolve to a
    # neighbour (2026-12-04: Tumbler's Burst 910120 after 910144 shifted Flanker's name and tooltip to Overdrive's).
    for row, texts in sorted(records, key=lambda r: r[0][0]):
        if row[0] in existing:
            continue
        row = list(row)
        for idx, text in texts.items():
            row[idx] = len(strings)
            strings += text.encode('utf-8') + b'\0'
        assert len(row) == f, 'record has %d fields, file %d' % (len(row), f)
        recs += struct.pack('<%dI' % f, *[x & 0xFFFFFFFF for x in row])
        added += 1
    open(out_path, 'wb').write(struct.pack('<4s4I', magic, n + added, f, sz, len(strings)) + bytes(recs) + bytes(strings))
    return added


def build_vow_spells(files, spell_src, extra=None):
    """m17-vows: the Vow buff spells (name, tooltip, icon) from vow_spells.json (sql/tools/gen_vow_spells.py writes it
    together with the server's spell_dbc rows). Spell.dbc goes into the patch whole (13 MB) once Vows exist."""
    # m19: every *_spells.json next to this script (vow_spells.json, lob_spells.json, ...) goes in together.
    here = os.path.dirname(os.path.abspath(__file__))
    data = {'spell': [], 'misc': [], 'effect': []}
    texts = {}   # existing spells with new text: {id: {field: text}} ("spell_text" in the json)
    for fn in sorted(os.listdir(here)):
        if fn.endswith('_spells.json'):
            part = json.load(open(os.path.join(here, fn), encoding='utf-8'))
            for k in data:
                data[k] += part.get(k, [])
            for t in part.get('spell_text', []):
                texts.setdefault(int(t['id']), {}).update({int(f): v for f, v in t['fields'].items()})
    for k in data:   # m43: ground marker rows
        data[k] += (extra or {}).get(k, [])
    if not data['spell']:
        return 0
    spell_out = os.path.join(OUT_DIR, 'Spell.vows.client.dbc')
    n = append_dbc_records(spell_src, spell_out, [(r['row'], {1: r['name'], 2: r['rank'], 3: r['desc'], 4: r['tooltip']})
                                                  for r in data['spell']], texts)
    files[b'DBFilesClient\\Spell.dbc'] = spell_out
    misc_src = files.get(b'DBFilesClient\\SpellMisc.dbc', os.path.join(SERVER_DBC_DIR, 'SpellMisc.dbc'))
    misc_out = os.path.join(OUT_DIR, 'SpellMisc.vows.client.dbc')
    append_dbc_records(misc_src, misc_out, [(r['row'], {}) for r in data['misc']])
    files[b'DBFilesClient\\SpellMisc.dbc'] = misc_out
    eff_out = os.path.join(OUT_DIR, 'SpellEffect.vows.client.dbc')
    append_dbc_records(os.path.join(SERVER_DBC_DIR, 'SpellEffect.dbc'), eff_out, [(r['row'], {}) for r in data['effect']])
    files[b'DBFilesClient\\SpellEffect.dbc'] = eff_out
    return n


def build_mpq(files, mpq_path):
    """files: {inner name (bytes): local path}. Plain MPQ v4 entries (the unlocked exe loads plain files)."""
    s = ctypes.WinDLL(DLL)
    s.SFileCreateArchive.argtypes = [ctypes.c_wchar_p, wintypes.DWORD, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p)]
    s.SFileCreateArchive.restype = wintypes.BOOL
    s.SFileAddFileEx.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_char_p, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD]
    s.SFileAddFileEx.restype = wintypes.BOOL
    s.SFileCloseArchive.argtypes = [ctypes.c_void_p]
    V4, LISTFILE, ATTRIBUTES = 0x03000000, 0x00100000, 0x00200000
    COMPRESS, REPLACE, ZLIB = 0x00000200, 0x80000000, 0x02
    if os.path.exists(mpq_path):
        os.remove(mpq_path)
    h = ctypes.c_void_p()
    if not s.SFileCreateArchive(mpq_path, V4 | LISTFILE | ATTRIBUTES, 2 * len(files) + 16, ctypes.byref(h)):
        raise SystemExit('SFileCreateArchive failed')
    try:
        for inner, local in files.items():
            if not s.SFileAddFileEx(h, local, inner, COMPRESS | REPLACE, ZLIB, ZLIB):
                raise SystemExit(f'SFileAddFileEx failed for {inner!r}')
    finally:
        s.SFileCloseArchive(h)
    # Read back (m43: with room for too few files StormLib dropped the later ones without an error).
    s.SFileOpenArchive.argtypes = [ctypes.c_wchar_p, wintypes.DWORD, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p)]
    s.SFileOpenFileEx.argtypes = [ctypes.c_void_p, ctypes.c_char_p, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p)]
    s.SFileGetFileSize.argtypes = [ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD)]
    s.SFileGetFileSize.restype = wintypes.DWORD
    s.SFileCloseFile.argtypes = [ctypes.c_void_p]
    h = ctypes.c_void_p()
    if not s.SFileOpenArchive(mpq_path, 0, 0x100, ctypes.byref(h)):
        raise SystemExit('cannot reopen the built patch')
    try:
        for inner, local in files.items():
            f = ctypes.c_void_p()
            if not s.SFileOpenFileEx(h, inner, 0, ctypes.byref(f)):
                raise SystemExit(f'{inner!r} is missing in the built patch')
            size = s.SFileGetFileSize(f, None)
            s.SFileCloseFile(f)
            if size != os.path.getsize(local):
                raise SystemExit(f'{inner!r}: {size} bytes in the patch, {os.path.getsize(local)} expected')
    finally:
        s.SFileCloseArchive(h)


def build_dk_spell_levels(path_out):
    """SpellLevels.dbc with the Death Knight levels of arpg_dk_spell_level (m15-death-knight-level-one): the spellbook shows
    when each spell comes. Fields: ID, SpellID, Difficulty, BaseLevel, MaxLevel, SpellLevel. Same rows mod_arpg puts into
    the server's SpellInfo."""
    if not conf_int('Arpg.DeathKnight.LevelOne', 1):
        return 0
    levels = {int(r[0]): int(r[1]) for r in db_rows('SELECT spell_id, level FROM arpg_dk_spell_level')}
    d, n, f, sz = read_dbc('SpellLevels.dbc')
    out = bytearray(d)
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        row = list(struct.unpack_from('<%dI' % f, out, off))
        if row[1] in levels:
            row[5] = levels[row[1]]
            row[3] = min(row[3], row[5])
            struct.pack_into('<%dI' % f, out, off, *row)
            changed += 1
    open(path_out, 'wb').write(out)
    return changed


def build_warlock_tank_role(path_out):
    """ChrSpecialization.dbc: Demonology (266) gets the tank role (owner 2026-12-05, m20b-warlock-tank: "allow ALL warlocks to
    queue as tanks") - the Dungeon Finder role check then offers Tank to warlocks. Fields: ID, BackgroundFile, ClassID,
    MasterySpellID, ?, OrderIndex, PetTalentType, Role (0 tank, 1 healer, 2 damage), ... The server keeps its own spec roles
    (bots unchanged); it accepts any role the client sends."""
    if not conf_int('Arpg.Warlock.TankRole', 1):
        return 0
    d, n, f, sz = read_dbc('ChrSpecialization.dbc')
    out = bytearray(d)
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        row = list(struct.unpack_from('<%dI' % f, out, off))
        if row[0] == 266 and row[7] != 0:
            row[7] = 0
            struct.pack_into('<%dI' % f, out, off, *row)
            changed += 1
    open(path_out, 'wb').write(out)
    return changed


def build_warlock_slash_recharge(path_out):
    """SpellCategory.dbc: Demonic Slash's charge category (1358, 3 charges) refills in Arpg.Warlock.SlashRechargeMs (owner
    2026-12-15, m20c-warlock-tank-dps; stock 4500). The server sets the same number in memory; the client needs it too or it
    shows (and refuses) a charge the server already gave back. Fields: ID, Flags, UsesPerWeek, Name, MaxCharges, ChargeRegenTime."""
    ms = conf_int('Arpg.Warlock.SlashRechargeMs', 3000)
    if not ms:
        return 0
    d, n, f, sz = read_dbc('SpellCategory.dbc')
    out = bytearray(d)
    changed = 0
    for i in range(n):
        off = 20 + i * sz
        row = list(struct.unpack_from('<%dI' % f, out, off))
        if row[0] == 1358 and row[5] != ms:
            row[5] = ms
            struct.pack_into('<%dI' % f, out, off, *row)
            changed += 1
    open(path_out, 'wb').write(out)
    return changed


def build_dk_outfits(path_out):
    """CharStartOutfit.dbc: Death Knight rows show the race's Warrior outfit at character creation (the server gives the
    same items, m15); a race without a DK row (Pandaren) gets one. 304-byte records: ID, race/class/sex/outfit bytes,
    ItemID[24], DisplayItemID[24], InventoryType[24], PetDisplayID, PetFamilyID."""
    if not conf_int('Arpg.DeathKnight.LevelOne', 1):
        return 0
    d = open(os.path.join(SERVER_DBC_DIR, 'CharStartOutfit.dbc'), 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    assert magic == b'WDBC' and sz == 304, 'unexpected CharStartOutfit layout'
    recs = [bytearray(d[20 + i * sz:20 + (i + 1) * sz]) for i in range(n)]
    strings = d[20 + n * sz:]
    key = lambda r: (r[4], r[5], r[6])   # race, class, sex
    warrior = {(r[4], r[6]): r for r in recs if r[5] == 1}
    dk = {(r[4], r[6]): r for r in recs if r[5] == 6}
    next_id = max(struct.unpack_from('<I', r, 0)[0] for r in recs) + 1
    changed = 0
    for (race, sex), w in sorted(warrior.items()):
        r = dk.get((race, sex))
        if r is None:
            r = bytearray(w)
            struct.pack_into('<I', r, 0, next_id)
            next_id += 1
            r[5] = 6
            recs.append(r)
        r[8:296] = w[8:296]
        changed += 1
    head = struct.pack('<4s4I', b'WDBC', len(recs), f, sz, ssz)
    open(path_out, 'wb').write(head + b''.join(bytes(r) for r in recs) + strings)
    return changed


SERVER_GEMPROP_DBC = r'D:\WoWMoPProject\ServerData\data\dbc\GemProperties.dbc'
GEMPROP_TEMPLATE = 1629   # Nightmare Tear: prismatic


def build_gemprops(path_out, effect_base):
    """m24-exotic-crafting: one GemProperties row per exotic gem (arpg_exotic.gem_properties), prismatic like Nightmare Tear,
    pointing at the effect's value-0 display row. The server needs them too (socketing checks sGemPropertiesStore)."""
    src = SERVER_GEMPROP_DBC + '.blizzard' if os.path.exists(SERVER_GEMPROP_DBC + '.blizzard') else SERVER_GEMPROP_DBC
    d = open(src, 'rb').read()
    magic, n, fields, rsz, ssz = struct.unpack('<4s4i', d[:20])
    assert magic == b'WDBC' and rsz == fields * 4, 'unexpected GemProperties layout'
    recs = d[20:20 + n * rsz]
    tail = d[20 + n * rsz:]
    tmpl = None
    for i in range(n):
        if struct.unpack_from('<I', recs, i * rsz)[0] == GEMPROP_TEMPLATE:
            tmpl = list(struct.unpack_from('<%dI' % fields, recs, i * rsz))
    assert tmpl, 'GemProperties template row missing'
    rows = bytearray()
    exotic = db_rows('SELECT effect_idx, gem_properties FROM arpg_exotic ORDER BY effect_idx')
    for idx, gp in exotic:
        r = list(tmpl)
        r[0], r[1] = int(gp), effect_base + int(idx) * EFFECT_ROWS_PER
        rows += struct.pack('<%dI' % fields, *r)
    out = struct.pack('<4s4i', b'WDBC', n + len(exotic), fields, rsz, ssz) + recs + bytes(rows) + tail
    open(path_out, 'wb').write(out)
    return len(exotic)


def main():
    if '--remove' in sys.argv:
        if os.path.exists(TARGET):
            os.remove(TARGET)
            print('removed', TARGET)
        return
    if '--addon-data' in sys.argv:   # ArpgUI data files only (no MPQ): /reload in game picks them up
        print('ZoneLevelData.lua: %d zones, %d continent labels' % write_zone_level_addon_data())
        print('MapAreas.lua: %d zones' % write_map_area_data())
        return
    base, stride = conf_int('Arpg.Display.EnchantBase', 60000), conf_int('Arpg.Display.EnchantStride', 2000)
    effect_base = conf_int('Arpg.Display.EffectBase', 100000)
    os.makedirs(OUT_DIR, exist_ok=True)
    dbc = os.path.join(OUT_DIR, 'SpellItemEnchantment.client.dbc')
    unique_base = conf_int('Arpg.Display.UniqueBase', 200000)
    urows = unique_power_rows(unique_base)
    rows = build_dbc(dbc, base, stride, effect_base, urows)
    mpq = os.path.join(OUT_DIR, 'arpg-client-patch.MPQ')
    suffix_base = conf_int('Arpg.Display.SuffixBase', 30000)
    srows = suffix_rows(suffix_base)
    suffix = os.path.join(OUT_DIR, 'ItemRandomSuffix.client.dbc')
    build_suffix_dbc(suffix, srows)
    charbase = os.path.join(OUT_DIR, 'CharBaseInfo.client.dbc')
    pairs = build_charbaseinfo(charbase)
    files = {b'DBFilesClient\\SpellItemEnchantment.dbc': dbc, b'DBFilesClient\\ItemRandomSuffix.dbc': suffix,
             b'DBFilesClient\\CharBaseInfo.dbc': charbase}
    gemprop = os.path.join(OUT_DIR, 'GemProperties.client.dbc')
    gems = build_gemprops(gemprop, effect_base)
    files[b'DBFilesClient\\GemProperties.dbc'] = gemprop
    eq_dbc = os.path.join(OUT_DIR, 'SpellEquippedItems.client.dbc')
    misc_dbc = os.path.join(OUT_DIR, 'SpellMisc.client.dbc')
    wskills = build_weapon_skills(eq_dbc, misc_dbc)
    if wskills:
        files[b'DBFilesClient\\SpellEquippedItems.dbc'] = eq_dbc
        files[b'DBFilesClient\\SpellMisc.dbc'] = misc_dbc
    indoor = build_indoor_mounts(files)
    combat_mounts = build_combat_mounts(files)
    lock_dbc = os.path.join(OUT_DIR, 'Lock.client.dbc')
    locks = build_gather_locks(lock_dbc)
    if locks:
        files[b'DBFilesClient\\Lock.dbc'] = lock_dbc
    totems_dbc = os.path.join(OUT_DIR, 'SpellTotems.client.dbc')
    no_tools = build_no_tools(totems_dbc)
    if no_tools:
        files[b'DBFilesClient\\SpellTotems.dbc'] = totems_dbc
    dk_levels = os.path.join(OUT_DIR, 'SpellLevels.client.dbc')
    dk_spells = build_dk_spell_levels(dk_levels)
    if dk_spells:
        files[b'DBFilesClient\\SpellLevels.dbc'] = dk_levels
    dk_outfit = os.path.join(OUT_DIR, 'CharStartOutfit.client.dbc')
    dk_outfits = build_dk_outfits(dk_outfit)
    if dk_outfits:
        files[b'DBFilesClient\\CharStartOutfit.dbc'] = dk_outfit
    wl_spec = os.path.join(OUT_DIR, 'ChrSpecialization.client.dbc')
    wl_tank = build_warlock_tank_role(wl_spec)
    if wl_tank:
        files[b'DBFilesClient\\ChrSpecialization.dbc'] = wl_spec
    wl_cat = os.path.join(OUT_DIR, 'SpellCategory.client.dbc')
    wl_slash = build_warlock_slash_recharge(wl_cat)
    if wl_slash:
        files[b'DBFilesClient\\SpellCategory.dbc'] = wl_cat
    levelup = build_levelup_mute(files)
    unbound = build_no_binding(files)
    spells = 0
    write_potion_addon_data()   # the potion tooltip text now comes from ArpgUI (Potions.lua) instead of Spell.dbc
    write_affix_addon_data()    # corpse-loot preview lines (ArpgUI LootTooltip.lua)
    write_map_area_data()       # zone -> world map area (ArpgUI UniqueAlert TomTom arrows)
    write_zone_level_addon_data()   # zone level ranges on the world map (ArpgUI ZoneLevels.lua)
    # Spell.dbc (potion tooltips) only on request: ArpgUI's Potions.lua shows the same text without a 13 MB file in the patch.
    # (2026-11-27: plain items / no new race-class pairs in game were the stock Wow-64.exe, not this file - use Wow-64-all.exe.)
    if '--spell' in sys.argv:
        spell = os.path.join(OUT_DIR, 'Spell.client.dbc')
        spells = build_spell_descriptions(spell)
        files[b'DBFilesClient\\Spell.dbc'] = spell
    # m43: our own ground shapes (models, textures, visual tables, marker spells)
    import importlib.util
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location('ground_shapes', os.path.join(here, 'ground_shapes.py'))
    ground_shapes = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(ground_shapes)
    shapes = ground_shapes.build(files, OUT_DIR, CLIENT_DATA, DLL)
    lob = json.load(open(os.path.join(here, 'lob_spells.json'), encoding='utf-8'))
    vows = build_vow_spells(files, files.get(b'DBFilesClient\\Spell.dbc', SERVER_SPELL_DBC), ground_shapes.spell_rows(lob))   # m17-vows buff spells
    build_mpq(files, mpq)
    print(f'built {mpq} ({os.path.getsize(mpq)} bytes): {rows} affix display rows (stats {base + 1}..{base + (len(STATS) - 1 + LAST_STRIDES) * stride - 1}, '
          f'effects {effect_base + EFFECT_ROWS_PER}..{effect_base + (len(EFFECTS) + 1) * EFFECT_ROWS_PER - 1})')
    print(f'  + {len(urows)} Unique power rows ({unique_base}+)')
    print(f'  + {len(srows)} random-suffix rows ({srows[0][0]}..{srows[-1][0]}) for 5 lines + item names')
    print(f'  + CharBaseInfo: {pairs} race x class pairs (any race, any class)')
    print(f'  + GemProperties: {gems} exotic gems (m24)')
    print(f'  + Spell: {spells} potion tooltips (% heal / mana, shared cooldown)')
    print(f'  + Vow buffs: {vows} spells (Spell / SpellMisc / SpellEffect)')
    print(f'  + Ground shapes: {shapes} markers (m43)')
    print(f'  + Indoor ground mounts: {indoor} SpellMisc rows without OUTDOORS_ONLY')
    print(f'  + Mounts in combat: {combat_mounts} SpellMisc rows without CANT_USED_IN_COMBAT')
    print(f'  + no soulbound: {unbound} items do not bind (Item-sparse.db2)' if unbound else '  + binding: stock')
    print(f'  + level-up glow hidden, {levelup} level-up sounds muted' if levelup else '  + level-up effect: stock')
    print(f'  + Lock: {locks} herb / ore / fishing skill requirements lifted (gather anywhere)')
    print(f'  + Profession tools: {no_tools} recipes without a tool (m75)')
    print(f'  + Death Knights: {dk_spells} spell levels, {dk_outfits} start outfits (m15)')
    print(f'  + Warlock tank role: Demonology = tank ({wl_tank} row, m20b)' if wl_tank else '  + Warlock tank role: stock')
    print(f'  + Demonic Slash charge refill: {conf_int("Arpg.Warlock.SlashRechargeMs", 3000)} ms (m20c)' if wl_slash
          else '  + Demonic Slash charge refill: stock')
    print(f'  + weapon skills: widened={wskills[0]} mainhand={wskills[1]} (server prints the same on startup)' if wskills
          else '  + weapon skills: off (Arpg.AnyWeapon.Skills 0)')
    if '--install' in sys.argv:
        shutil.copyfile(mpq, TARGET)
        print('installed', TARGET)
    if '--server' in sys.argv:
        # The server must know the suffix ids too (chat links validate them). One-time backup of Blizzard's file.
        backup = SERVER_SUFFIX_DBC + '.blizzard'
        if not os.path.exists(backup):
            shutil.copyfile(SERVER_SUFFIX_DBC, backup)
        build_suffix_dbc_from(backup, SERVER_SUFFIX_DBC, srows)
        print('server', SERVER_SUFFIX_DBC, '(original kept as .blizzard; restart the world server to load it)')
        # Same CharBaseInfo on the server (it doesn't read it today; kept identical so both sides agree).
        server_cb = os.path.join(os.path.dirname(SERVER_SUFFIX_DBC), 'CharBaseInfo.dbc')
        if not os.path.exists(server_cb + '.blizzard'):
            shutil.copyfile(server_cb, server_cb + '.blizzard')
        shutil.copyfile(charbase, server_cb)
        print('server', server_cb, '(original kept as .blizzard)')
        # m24: exotic gems must be known to the server's socket checks.
        if not os.path.exists(SERVER_GEMPROP_DBC + '.blizzard'):
            shutil.copyfile(SERVER_GEMPROP_DBC, SERVER_GEMPROP_DBC + '.blizzard')
        shutil.copyfile(gemprop, SERVER_GEMPROP_DBC)
        print('server', SERVER_GEMPROP_DBC, '(original kept as .blizzard)')


if __name__ == '__main__':
    main()
