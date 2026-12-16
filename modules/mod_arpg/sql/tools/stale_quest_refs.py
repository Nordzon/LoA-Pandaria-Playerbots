# Lists upstream C++ quest checks on a quest id nobody offers while a same-title quest is offered (pre-Cataclysm id kept in
# the script). Read-only. Usage: py -I modules/mod_arpg/sql/tools/stale_quest_refs.py
import re, os, subprocess, sys
root = r'D:\WoWMoPProject\LoA-Pandaria-Playerbots\src\server\scripts'
call = re.compile(r'(GetQuestStatus|GetQuestRewardStatus|IsActiveQuest|HasQuest|CanTakeQuest|SetQuestStatus|CompleteQuest|AreaExploredOrEventHappens|GroupEventHappens)\(\s*([A-Z0-9_]+)\s*[,)]')
const = re.compile(r'\b([A-Z][A-Z0-9_]*)\s*=\s*(\d+)')
define = re.compile(r'#define\s+([A-Z][A-Z0-9_]*)\s+(\d+)')
uses = {}
for dp, _, fs in os.walk(root):
    for fn in fs:
        if not fn.endswith('.cpp'): continue
        p = os.path.join(dp, fn); t = open(p, encoding='utf-8', errors='replace').read()
        consts = dict(const.findall(t)); consts.update(define.findall(t))
        for m in call.finditer(t):
            v = m.group(2)
            q = int(v) if v.isdigit() else int(consts[v]) if v in consts else None
            if q: uses.setdefault(q, set()).add(os.path.relpath(p, root))
mysql = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
cnf = r'D:\WoWMoPProject\LoA-Pandaria-Playerbots\arpg\scripts\mysql.local.cnf'
def rows(sql):
    o = subprocess.run([mysql, '--defaults-extra-file=' + cnf, '-D', 'world', '-B', '-N', '-e', sql], capture_output=True, text=True).stdout
    return [l.split('\t') for l in o.splitlines() if l.strip()]
offered = {int(r[0]) for r in rows('SELECT quest FROM creature_queststarter UNION SELECT quest FROM gameobject_queststarter UNION SELECT ID FROM quest_template WHERE StartItem>0 UNION SELECT startquest FROM item_template WHERE startquest>0')}
title = {int(r[0]): r[1] for r in rows('SELECT ID, LogTitle FROM quest_template')}
bytitle = {}
for q, tt in title.items(): bytitle.setdefault(tt, []).append(q)
out = []
for q in sorted(uses):
    if q not in title or q in offered: continue
    twins = [x for x in bytitle.get(title[q], []) if x != q and x in offered]
    if twins:
        out.append((q, title[q], twins, sorted(uses[q])))
for q, tt, tw, files in out:
    print(f'{q}\t{tt}\tlive: {",".join(map(str, tw))}\t{"; ".join(files)}')
print(len(out), 'stale quest checks', file=sys.stderr)
