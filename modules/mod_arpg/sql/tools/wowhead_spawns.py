"""Candidate spawn points for creatures / objects missing in our world DB, from Wowhead's map pins (change q4-pandaria-quests).

TrinityCore's TDB has almost no Pandaria (552 creature spawns on map 870), so Wowhead's map pins are the reference instead.
For each entry: fetch https://www.wowhead.com/<npc|object>=<id>, read g_mapperData (zone id -> % coordinates), convert with the
zone's WorldMapArea.dbc bounds to world x / y, and take z (and the reference) from the nearest spawn we already have (creature or
object, 2D distance). Only pins in the zone's own map (uiMapName given) are used; old per-floor pins (dungeon levels) are skipped.
Wowhead rounds to 0.1 %, so x / y are good to about 5 yd; check z in game.

Usage: python wowhead_spawns.py npc|object <id> [<id> ...]  -> TSV on stdout:
       kind id zone x y z nearest_dist nearest_desc
Cache: D:\\WoWMoPProject\\ServerData\\reference\\wowhead\\<kind>=<id>.html (delete to refetch).
"""
import json
import math
import os
import re
import struct
import subprocess
import sys
import time
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
DBC = r'D:\WoWMoPProject\ServerData\data\dbc'
CACHE = r'D:\WoWMoPProject\ServerData\reference\wowhead'


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    return [l.split('\t') for l in out.splitlines() if l]


def zone_bounds():
    d = open(os.path.join(DBC, 'WorldMapArea.dbc'), 'rb').read()
    _, n, f, sz, _ = struct.unpack('<4s4I', d[:20])
    out = {}
    for i in range(n):
        raw = d[20 + i * sz:20 + (i + 1) * sz]
        ints = struct.unpack('<%dI' % f, raw)
        fl = struct.unpack('<%df' % f, raw)
        area = ints[2]
        if area and area not in out:   # first row of the zone = its own map (later rows are terrain variants)
            out[area] = (ints[1], fl[4], fl[5], fl[6], fl[7])   # map, left, right, top, bottom
    return out


def page(kind, eid):
    os.makedirs(CACHE, exist_ok=True)
    path = os.path.join(CACHE, '%s=%d.html' % (kind, eid))
    if not os.path.exists(path):
        req = urllib.request.Request('https://www.wowhead.com/%s=%d' % (kind, eid), headers={'User-Agent': 'Mozilla/5.0'})
        with urllib.request.urlopen(req, timeout=30) as r:
            open(path, 'wb').write(r.read())
        time.sleep(1.5)   # be polite
    return open(path, encoding='utf-8', errors='replace').read()


def pins(html):
    m = re.search(r'g_mapperData = (\{.*?\});', html)
    if not m:
        return []
    data = json.loads(m.group(1))
    out = []
    for zone, v in data.items():
        if isinstance(v, list):   # current format: list of maps; take the zone's own map only
            for e in v:
                if e.get('uiMapName') and 'coords' in e:
                    out += [(int(zone), c[0], c[1]) for c in e['coords']]
    return out


def main():
    kind = sys.argv[1]
    ids = [int(x) for x in sys.argv[2:]]
    bounds = zone_bounds()
    for eid in ids:
        found = pins(page(kind, eid))
        if not found:
            print('%s\t%d\t-\t-\t-\t-\t-\tno usable pins' % (kind, eid))
            continue
        for zone, px, py in found:
            if zone not in bounds:
                print('%s\t%d\t%d\t-\t-\t-\t-\tzone without bounds' % (kind, eid, zone))
                continue
            mp, left, right, top, bottom = bounds[zone]
            y = left - px / 100.0 * (left - right)
            x = top - py / 100.0 * (top - bottom)
            near = q("SELECT 'c', guid, id, position_x, position_y, position_z FROM creature WHERE map = %d AND position_x BETWEEN %f AND %f "
                     "AND position_y BETWEEN %f AND %f UNION ALL SELECT 'g', guid, id, position_x, position_y, position_z FROM gameobject "
                     "WHERE map = %d AND position_x BETWEEN %f AND %f AND position_y BETWEEN %f AND %f" %
                     (mp, x - 40, x + 40, y - 40, y + 40, mp, x - 40, x + 40, y - 40, y + 40))
            best = None
            for r in near:
                dd = math.hypot(float(r[3]) - x, float(r[4]) - y)
                if best is None or dd < best[0]:
                    best = (dd, r)
            if best:
                print('%s\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.1f\t%s %s entry %s' % (kind, eid, zone, x, y, float(best[1][5]), best[0],
                                                                         best[1][0], best[1][1], best[1][2]))
            else:
                print('%s\t%d\t%d\t%.2f\t%.2f\t-\t-\tno spawn within 40 yd (z unknown)' % (kind, eid, zone, x, y))


if __name__ == '__main__':
    main()
