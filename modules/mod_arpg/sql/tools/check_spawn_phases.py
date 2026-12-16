"""Our hand / generated spawns (creature guid >= 9200000, gameobject guid >= 9300000) that a player in a phased area cannot see.

spell_area gives players a phase aura (SPELL_AURA_PHASE 261, misc = phase mask) in some areas / zones; such an aura replaces
the normal phase 1, so a spawn there with phaseMask 1 only is invisible to every player holding the aura (quest pass 40:
Landfall dailies, Bixy and the Faulty Valves). Read-only. Usage: py -I check_spawn_phases.py
"""
import os, struct, subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
DBC = os.path.join(os.path.dirname(ROOT), 'ServerData', 'data', 'dbc', 'SpellEffect.dbc')


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-N', '-B', 'world', '-e', sql],
                         capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    return [l.split('\t') for l in out.splitlines() if l]


def main():
    d = open(DBC, 'rb').read()
    _, n, f, sz, _ = struct.unpack('<4s4I', d[:20])
    phase = {}
    for i in range(n):
        e = struct.unpack_from('<%dI' % f, d, 20 + i * sz)
        if e[2] == 6 and e[4] == 261:          # APPLY_AURA, SPELL_AURA_PHASE
            phase[e[27]] = e[13]
    areas = {}
    for r in q("SELECT spell, area FROM spell_area"):
        s, a = int(r[0]), int(r[1])
        if s in phase:
            areas.setdefault(a, set()).add(phase[s])
    found = 0
    for kind, sql in (('creature', "SELECT guid, id, areaId, zoneId, phaseMask FROM creature WHERE guid >= 9200000"),
                      ('gameobject', "SELECT guid, id, areaId, zoneId, phaseMask FROM gameobject WHERE guid >= 9300000")):
        for r in q(sql):
            g, e, a, z, pm = map(int, r)
            ph = areas.get(a, set()) | areas.get(z, set())
            if ph and not any(pm & m for m in ph):
                found += 1
                print('%s\t%d\tentry %d\tarea %d\tzone %d\tphaseMask %d\tarea phases %s' % (kind, g, e, a, z, pm, sorted(ph)))
    print('%d spawn(s) invisible to players holding the area phase aura' % found)


if __name__ == '__main__':
    main()
