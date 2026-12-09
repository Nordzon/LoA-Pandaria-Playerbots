"""Check the audit's "not offered" quests on Wowhead (change q4-pandaria-quests, fix-quests skill).
A quest with no quest giver in our DB is usually one Blizzard cut. For each one listed under "## Not offered" in
docs/PANDARIA-QUEST-AUDIT.md (or given ids), fetch https://www.wowhead.com/quest=<id> (cached) and report:
  - cut: the page says "no longer available" (ignore these),
  - start / end: who gives / takes it on Wowhead (npc=ID or object=ID or item=ID),
  - ours: whether that NPC / object exists in our world DB (template, spawns), so the fix is a giver link or a spawn.
Usage: python wowhead_quests.py [--ids 1,2,3]   -> TSV on stdout:
       quest title cut start_kind start_id start_name start_spawns end_kind end_id end_name end_spawns
Cache: D:\\WoWMoPProject\\ServerData\\reference\\wowhead\\quest=<id>.html (delete to refetch).
"""
import os
import re
import subprocess
import sys
import time
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
CACHE = r'D:\WoWMoPProject\ServerData\reference\wowhead'
AUDIT = os.path.join(ROOT, 'docs', 'PANDARIA-QUEST-AUDIT.md')


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    return [l.split('\t') for l in out.splitlines() if l]


def page(qid):
    path = os.path.join(CACHE, 'quest=%d.html' % qid)
    if os.path.exists(path):
        return open(path, encoding='utf-8').read()
    req = urllib.request.Request('https://www.wowhead.com/quest=%d' % qid, headers={'User-Agent': 'Mozilla/5.0'})
    with urllib.request.urlopen(req, timeout=30) as r:
        d = r.read().decode('utf-8', 'replace')
    os.makedirs(CACHE, exist_ok=True)
    open(path, 'w', encoding='utf-8').write(d)
    time.sleep(float(os.environ.get('WH_DELAY', '1.0')))
    return d


def who(d, label):
    m = re.search(label + r': ?\[url=\\?/(npc|object|item)=(\d+)(?:\\?/[^\]]*)?\]([^\[]*)\[', d)
    return (m.group(1), int(m.group(2)), m.group(3)) if m else ('-', 0, '-')


def spawns(kind, eid):
    if kind == 'npc':
        r = q('SELECT (SELECT COUNT(*) FROM creature_template WHERE entry = %d), (SELECT COUNT(*) FROM creature WHERE id = %d)' % (eid, eid))
    elif kind == 'object':
        r = q('SELECT (SELECT COUNT(*) FROM gameobject_template WHERE entry = %d), (SELECT COUNT(*) FROM gameobject WHERE id = %d)' % (eid, eid))
    elif kind == 'item':
        r = q('SELECT (SELECT COUNT(*) FROM item_template WHERE entry = %d), 0' % eid)
    else:
        return '-'
    t, n = r[0] if r else ('0', '0')
    return 'no template' if t == '0' else n


def main():
    ids = []
    if '--ids' in sys.argv:
        ids = [(int(x), '') for x in sys.argv[sys.argv.index('--ids') + 1].split(',')]
    else:
        text = open(AUDIT, encoding='utf-8').read()
        sect = text[text.index('## Not offered'):]
        for line in sect.splitlines():
            if line.startswith('- '):
                for m in re.finditer(r'(\d{4,6}) (.*?)(?=, \d{4,6} |$)', line.split(': ', 1)[1]):
                    ids.append((int(m.group(1)), m.group(2)))
    for qid, title in ids:
        try:
            d = page(qid)
        except Exception as e:  # noqa: BLE001 - report and go on
            print('%d\t%s\terror %s' % (qid, title, e))
            continue
        cut = 'cut' if re.search(r'no longer available|has been removed|is not available|marked obsolete', d, re.I) else 'live'
        sk, sid, sn = who(d, 'Start')
        ek, eid, en = who(d, 'End')
        print('\t'.join(str(x) for x in (qid, title, cut, sk, sid, sn, spawns(sk, sid), ek, eid, en, spawns(ek, eid))))
        sys.stdout.flush()


if __name__ == '__main__':
    main()
