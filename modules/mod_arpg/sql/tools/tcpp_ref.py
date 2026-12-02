"""Reference copy of The Cataclysm Preservation Project's world database (TrinityCore 4.3.4 fork, GPL) and a per-quest
comparison with ours (change q2-tcpp-import, owner 2026-12-02: "grab the scripts off someone else's core").

Most 1-60 quests are the Cataclysm revamp, which MoP kept; TCPP scripts them well, our upstream often doesn't.

  py -I tcpp_ref.py build           TDB dump (ServerData/tcpp/tdb/*.sql) -> ServerData/tcpp/tcpp_world.sqlite (all tables)
  py -I tcpp_ref.py quest <id>      every creature the quest uses, ours vs theirs: template AI, click spells, SmartAI (entry
                                    and per-spawn, spawns matched by position), conditions, vehicle passengers, waypoints

Read-only on both sides: it writes nothing to our database. The dump is fetched by hand from the TCPP releases page
(TDB_full_434.*.7z, unpacked with Windows tar) - see docs/CODEMAP.md.
"""
import glob
import math
import os
import re
import sqlite3
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
TCPP = r'D:\WoWMoPProject\ServerData\tcpp'
DB = os.path.join(TCPP, 'tcpp_world.sqlite')
MATCH_YD = 8.0   # a TCPP spawn and ours are "the same" within this distance (same entry, same map)


# ------------------------------------------------------------------ dump -> sqlite
def parse_values(s, i):
    """Rows of an INSERT ... VALUES (...),(...); starting at s[i] == '('. Yields lists of python values."""
    n = len(s)
    while i < n:
        while i < n and s[i] in ' ,\r\n':
            i += 1
        if i >= n or s[i] != '(':
            return
        i += 1
        row, tok = [], None
        while True:
            c = s[i]
            if c == "'":
                i += 1
                buf = []
                while True:
                    c = s[i]
                    if c == '\\':
                        nx = s[i + 1]
                        buf.append({'n': '\n', 'r': '\r', 't': '\t', '0': '\0'}.get(nx, nx))
                        i += 2
                    elif c == "'":
                        if s[i + 1] == "'":
                            buf.append("'")
                            i += 2
                        else:
                            i += 1
                            break
                    else:
                        buf.append(c)
                        i += 1
                tok = ''.join(buf)
            elif c == ',' or c == ')':
                if not isinstance(tok, str) or tok is None:
                    pass
                row.append(tok)
                tok = None
                i += 1
                if c == ')':
                    break
            else:
                j = i
                while s[j] not in ',)':
                    j += 1
                raw = s[i:j].strip()
                if raw.upper() == 'NULL':
                    tok = None
                else:
                    try:
                        tok = int(raw)
                    except ValueError:
                        try:
                            tok = float(raw)
                        except ValueError:
                            tok = raw
                i = j
        yield row


def build():
    dumps = sorted(glob.glob(os.path.join(TCPP, 'tdb', 'TDB_full_world_*.sql')))
    if not dumps:
        sys.exit('no dump in %s\\tdb (download TDB_full_434.*.7z from the TCPP releases, unpack with tar -xf)' % TCPP)
    if os.path.exists(DB):
        os.remove(DB)
    con = sqlite3.connect(DB)
    cols, table, n_rows = {}, None, 0
    with open(dumps[-1], encoding='utf-8', errors='replace') as f:
        for line in f:
            m = re.match(r'CREATE TABLE `(\w+)`', line)
            if m:
                table, cols[m.group(1)] = m.group(1), []
                continue
            if table and line.startswith('  `'):
                cols[table].append(re.match(r'  `(\w+)`', line).group(1))
                continue
            if table and line.startswith(')'):
                con.execute('CREATE TABLE "%s" (%s)' % (table, ','.join('"%s"' % c for c in cols[table])))
                table = None
                continue
            m = re.match(r'INSERT INTO `(\w+)` VALUES ', line)
            if m:
                t = m.group(1)
                q = 'INSERT INTO "%s" VALUES (%s)' % (t, ','.join('?' * len(cols[t])))
                rows = list(parse_values(line, m.end()))
                con.executemany(q, rows)
                n_rows += len(rows)
    for t, c in (('creature', 'id'), ('creature', 'guid'), ('smart_scripts', 'entryorguid'), ('conditions', 'SourceGroup'),
                 ('conditions', 'ConditionValue1'), ('npc_spellclick_spells', 'npc_entry'), ('creature_template', 'entry'),
                 ('waypoint_data', 'id'), ('waypoints', 'entry'), ('creature_queststarter', 'quest'),
                 ('creature_questender', 'quest')):
        if t in cols and c in cols[t]:
            con.execute('CREATE INDEX "ix_%s_%s" ON "%s" ("%s")' % (t, c, t, c))
    con.commit()
    print('built %s: %d tables, %d rows from %s' % (DB, len(cols), n_rows, os.path.basename(dumps[-1])))


# ------------------------------------------------------------------ access to both sides
def ours(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-e', sql],
                         capture_output=True, text=True)
    if out.returncode:
        return [], []
    lines = out.stdout.splitlines()
    if not lines:
        return [], []
    head = lines[0].split('\t')
    return head, [dict(zip(head, l.split('\t'))) for l in lines[1:]]


class Theirs:
    def __init__(self):
        if not os.path.exists(DB):
            sys.exit('run "tcpp_ref.py build" first')
        self.con = sqlite3.connect(DB)
        self.con.row_factory = sqlite3.Row

    def has(self, table):
        return bool(self.con.execute("SELECT 1 FROM sqlite_master WHERE name = ?", (table,)).fetchone())

    def rows(self, sql, *args):
        try:
            return [dict(r) for r in self.con.execute(sql, args)]
        except sqlite3.OperationalError:
            return []


def num(v):
    try:
        return float(v)
    except (TypeError, ValueError):
        return 0.0


# ------------------------------------------------------------------ quest comparison
SAI_SHOW = ('id', 'link', 'event_type', 'event_param1', 'event_param2', 'action_type', 'action_param1', 'action_param2',
            'action_param3', 'target_type', 'target_x', 'target_y', 'target_z', 'comment')


def sai_line(r):
    return '  '.join('%s=%s' % (k, r.get(k)) for k in SAI_SHOW if k in r and str(r.get(k)) not in ('0', '0.0', '', 'None')
                     or k in ('event_type', 'action_type'))


def involved_entries(qid, th):
    """Creature entries a quest uses, from both databases."""
    e = set()
    for t in ('creature_queststarter', 'creature_questender'):
        e |= {int(r['id']) for r in ours('SELECT id FROM %s WHERE quest = %d' % (t, qid))[1]}
        e |= {int(r['id']) for r in th.rows('SELECT id FROM %s WHERE quest = ?' % t, qid)}
    e |= {int(r['objectId']) for r in ours('SELECT objectId FROM quest_objective WHERE questId = %d AND type = 0' % qid)[1]
          if int(r['objectId']) > 0}
    for r in th.rows('SELECT * FROM quest_template WHERE ID = ?', qid):
        for k, v in r.items():
            if re.match(r'RequiredNpcOrGo\d$', k) and v and int(v) > 0:
                e.add(int(v))
    # Spellclick / gossip / SAI conditions on the quest (e.g. "click allowed while on quest X").
    cond = 'ConditionTypeOrReference IN (8, 9, 14, 28, 47) AND ConditionValue1 = %d' % qid
    for r in ours('SELECT SourceTypeOrReferenceId t, SourceGroup g, SourceEntry s FROM conditions WHERE ' + cond)[1]:
        if r['t'] == '18':
            e.add(int(r['g']))
    for r in th.rows('SELECT SourceTypeOrReferenceId t, SourceGroup g, SourceEntry s FROM conditions WHERE ' + cond):
        if r['t'] == 18:
            e.add(int(r['g']))
    # SAI that gives this quest's credit (event happened) - entry or spawn.
    for side in ('ours', 'theirs'):
        rows = (ours('SELECT entryorguid FROM smart_scripts WHERE source_type = 0 AND action_type = 15 AND action_param1 = %d'
                     % qid)[1] if side == 'ours' else
                th.rows('SELECT entryorguid FROM smart_scripts WHERE source_type = 0 AND action_type = 15 AND action_param1 = ?',
                        qid))
        for r in rows:
            g = int(r['entryorguid'])
            if g > 0:
                e.add(g)
            else:
                src = (ours('SELECT id FROM creature WHERE guid = %d' % -g)[1] if side == 'ours'
                       else th.rows('SELECT id FROM creature WHERE guid = ?', -g))
                e |= {int(x['id']) for x in src}
    # Vehicle passengers of those (one level).
    for ent in list(e):
        e |= {int(r['accessory_entry']) for r in ours('SELECT accessory_entry FROM vehicle_template_accessory WHERE entry = %d'
                                                       % ent)[1]}
        e |= {int(r['accessory_entry']) for r in th.rows('SELECT accessory_entry FROM vehicle_template_accessory WHERE entry = ?',
                                                          ent)}
    return sorted(e)


def compare_entry(ent, th, out):
    _, ot = ours('SELECT entry, name, AIName, ScriptName, VehicleId, npcflag FROM creature_template WHERE entry = %d' % ent)
    tt = th.rows('SELECT entry, name, AIName, ScriptName, VehicleId, npcflag FROM creature_template WHERE entry = ?', ent)
    name = (ot or tt or [{'name': '?'}])[0]['name']
    out.append('\n=== %d %s' % (ent, name))
    for label, r in (('ours  ', ot[0] if ot else None), ('theirs', tt[0] if tt else None)):
        out.append('  %s template: %s' % (label, 'none' if not r else
                   'AI=%r Script=%r Vehicle=%s npcflag=%s' % (r['AIName'], r['ScriptName'], r['VehicleId'], r['npcflag'])))
    _, oa = ours('SELECT auras FROM creature_template_addon WHERE entry = %d' % ent)
    ta = th.rows('SELECT auras FROM creature_template_addon WHERE entry = ?', ent)
    if oa or ta:
        out.append('  ours   auras: %s' % (oa[0]['auras'] if oa else '-'))
        out.append('  theirs auras: %s' % (ta[0]['auras'] if ta else '-'))
    _, osc = ours('SELECT spell_id, cast_flags, user_type FROM npc_spellclick_spells WHERE npc_entry = %d' % ent)
    tsc = th.rows('SELECT spell_id, cast_flags, user_type FROM npc_spellclick_spells WHERE npc_entry = ?', ent)
    if osc or tsc:
        out.append('  ours   spellclick: %s' % [(r['spell_id'], r['cast_flags']) for r in osc])
        out.append('  theirs spellclick: %s' % [(r['spell_id'], r['cast_flags']) for r in tsc])
    _, ova = ours('SELECT accessory_entry, seat_id FROM vehicle_template_accessory WHERE entry = %d' % ent)
    tva = th.rows('SELECT accessory_entry, seat_id FROM vehicle_template_accessory WHERE entry = ?', ent)
    if ova or tva:
        out.append('  ours   passengers: %s' % [(r['accessory_entry'], r['seat_id']) for r in ova])
        out.append('  theirs passengers: %s' % [(r['accessory_entry'], r['seat_id']) for r in tva])
    # Spawns, matched by position, so per-spawn scripts and waypoints line up.
    _, osp = ours('SELECT guid, map, position_x x, position_y y, position_z z FROM creature WHERE id = %d' % ent)
    tsp = th.rows('SELECT guid, map, position_x x, position_y y, position_z z FROM creature WHERE id = ?', ent)
    pairs = []
    for t in tsp:
        best = min(osp, key=lambda o: math.hypot(num(o['x']) - t['x'], num(o['y']) - t['y']) if int(o['map']) == t['map']
                   else 1e9, default=None)
        d = math.hypot(num(best['x']) - t['x'], num(best['y']) - t['y']) if best else 1e9
        pairs.append((t, best if best and d <= MATCH_YD and int(best['map']) == t['map'] else None))
    out.append('  spawns: ours %d, theirs %d, matched %d' % (len(osp), len(tsp), sum(1 for _, o in pairs if o)))
    # SmartAI: entry scripts, then per-spawn scripts of matched spawns.
    _, osai = ours('SELECT * FROM smart_scripts WHERE source_type = 0 AND entryorguid = %d ORDER BY id' % ent)
    tsai = th.rows('SELECT * FROM smart_scripts WHERE source_type = 0 AND entryorguid = ? ORDER BY id', ent)
    if osai or tsai:
        out.append('  SAI (entry) ours %d / theirs %d rows' % (len(osai), len(tsai)))
        out += ['    ours   ' + sai_line(r) for r in osai] + ['    theirs ' + sai_line(r) for r in tsai]
    for t, o in pairs:
        ts = th.rows('SELECT * FROM smart_scripts WHERE source_type = 0 AND entryorguid = ? ORDER BY id', -t['guid'])
        os_ = ours('SELECT * FROM smart_scripts WHERE source_type = 0 AND entryorguid = %d ORDER BY id' % -int(o['guid']))[1] if o else []
        if ts or os_:
            out.append('  SAI (spawn ours %s / theirs %s at %.0f,%.0f) ours %d / theirs %d rows'
                       % (o['guid'] if o else '-', t['guid'], t['x'], t['y'], len(os_), len(ts)))
            out += ['    ours   ' + sai_line(r) for r in os_] + ['    theirs ' + sai_line(r) for r in ts]
    # Action lists (source_type 9: entry*100+n) the entry's scripts call.
    for side, rows in (('ours', osai), ('theirs', tsai)):
        lists = {int(r['action_param1']) for r in rows if str(r.get('action_type')) == '80'}
        for al in sorted(lists):
            rr = (ours('SELECT * FROM smart_scripts WHERE source_type = 9 AND entryorguid = %d ORDER BY id' % al)[1]
                  if side == 'ours' else th.rows('SELECT * FROM smart_scripts WHERE source_type = 9 AND entryorguid = ? ORDER BY id', al))
            out.append('  %s action list %d: %d rows' % (side, al, len(rr)))
            out += ['    %-6s ' % side + sai_line(r) for r in rr]
    # Waypoints keyed by entry (SAI "start waypoint" uses the entry or an explicit path id).
    _, ow = ours('SELECT COUNT(*) n FROM waypoints WHERE entry = %d' % ent)
    tw = th.rows('SELECT COUNT(*) n FROM waypoints WHERE entry = ?', ent)
    if (ow and ow[0]['n'] != '0') or (tw and tw[0]['n']):
        out.append('  waypoints (entry): ours %s, theirs %s' % (ow[0]['n'] if ow else '-', tw[0]['n'] if tw else '-'))
    # Conditions touching this entry (spellclick, gossip, SAI).
    _, oc = ours('SELECT SourceTypeOrReferenceId t, SourceGroup g, SourceEntry s, ConditionTypeOrReference c, ConditionValue1 v1, '
                 'NegativeCondition neg, Comment FROM conditions WHERE (SourceTypeOrReferenceId = 18 AND SourceGroup = %d) OR '
                 '(SourceTypeOrReferenceId = 22 AND SourceEntry = %d)' % (ent, ent))
    tc = th.rows('SELECT SourceTypeOrReferenceId t, SourceGroup g, SourceEntry s, ConditionTypeOrReference c, ConditionValue1 v1, '
                 'NegativeCondition neg, Comment FROM conditions WHERE (SourceTypeOrReferenceId = 18 AND SourceGroup = ?) OR '
                 '(SourceTypeOrReferenceId = 22 AND SourceEntry = ?)', ent, ent)
    if oc or tc:
        out.append('  conditions ours %d / theirs %d' % (len(oc), len(tc)))
        out += ['    ours   type%s %s cond%s=%s neg%s %s' % (r['t'], r['s'], r['c'], r['v1'], r['neg'], r['Comment']) for r in oc]
        out += ['    theirs type%s %s cond%s=%s neg%s %s' % (r['t'], r['s'], r['c'], r['v1'], r['neg'], r['Comment']) for r in tc]


def quest(qid):
    th = Theirs()
    _, oq = ours('SELECT ID, LogTitle FROM quest_template WHERE ID = %d' % qid)
    _, oa = ours('SELECT SpecialFlags FROM quest_template_addon WHERE ID = %d' % qid)
    ta = th.rows('SELECT SpecialFlags FROM quest_template_addon WHERE ID = ?', qid)
    out = ['quest %d %s' % (qid, oq[0]['LogTitle'] if oq else '(not in our DB)'),
           'SpecialFlags ours %s / theirs %s' % (oa[0]['SpecialFlags'] if oa else '-', ta[0]['SpecialFlags'] if ta else '-')]
    for side, rows in (('ours', ours('SELECT entryorguid, event_type FROM smart_scripts WHERE action_type = 15 AND action_param1 = %d'
                                     % qid)[1]),
                       ('theirs', th.rows('SELECT entryorguid, event_type FROM smart_scripts WHERE action_type = 15 AND '
                                          'action_param1 = ?', qid))):
        out.append('credit (SAI "event happened") %s: %s' % (side, [(r['entryorguid'], r['event_type']) for r in rows] or 'none'))
    ents = involved_entries(qid, th)
    out.append('creatures involved: %s' % ents)
    for e in ents:
        compare_entry(e, th, out)
    print('\n'.join(out))


if __name__ == '__main__':
    if len(sys.argv) >= 2 and sys.argv[1] == 'build':
        build()
    elif len(sys.argv) >= 3 and sys.argv[1] == 'quest':
        for a in sys.argv[2:]:
            quest(int(a))
    else:
        print(__doc__)
