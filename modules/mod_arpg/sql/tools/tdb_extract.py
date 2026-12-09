"""Extract a few tables from a TrinityCore TDB world dump (.sql) into TSV files, without importing it (change q4-pandaria-quests).

The TDB is a REFERENCE only (retail TrinityCore data): our tools read the TSVs to find spawns / quest givers missing here.
Usage: python tdb_extract.py <TDB_full_world_*.sql> <out dir> [table ...]
Each <table>.tsv starts with a header line of column names; NULL becomes \\N; tabs / newlines in strings become spaces.
"""
import os
import re
import sys

DEFAULT_TABLES = ['creature', 'gameobject', 'creature_template', 'gameobject_template', 'creature_queststarter',
                  'creature_questender', 'gameobject_queststarter', 'gameobject_questender', 'smart_scripts',
                  'creature_template_addon', 'creature_addon', 'gameobject_addon', 'conditions', 'spell_script_names',
                  'quest_template', 'quest_objectives', 'npc_spellclick_spells', 'creature_text', 'gossip_menu_option',
                  'areatrigger_scripts', 'spawn_group', 'phase_area']


def parse_values(s, i):
    """Yield tuples from 'VALUES (..),(..);' starting at s[i] == '('."""
    n = len(s)
    while i < n:
        while i < n and s[i] in ' ,\r\n':
            i += 1
        if i >= n or s[i] != '(':
            return
        i += 1
        row, cur, quoted = [], [], False
        while i < n:
            c = s[i]
            if quoted:
                if c == '\\':
                    nxt = s[i + 1]
                    cur.append({'n': ' ', 'r': ' ', 't': ' ', '0': ''}.get(nxt, nxt))
                    i += 2
                    continue
                if c == "'":
                    if i + 1 < n and s[i + 1] == "'":
                        cur.append("'")
                        i += 2
                        continue
                    quoted = False
                else:
                    cur.append(' ' if c in '\t\r\n' else c)
                i += 1
                continue
            if c == "'":
                quoted = True
            elif c == ',':
                v = ''.join(cur)
                row.append('\\N' if v == 'NULL' else v)
                cur = []
            elif c == ')':
                v = ''.join(cur)
                row.append('\\N' if v == 'NULL' else v)
                i += 1
                yield row
                break
            else:
                cur.append(c)
            i += 1


def main():
    src, out = sys.argv[1], sys.argv[2]
    want = set(sys.argv[3:] or DEFAULT_TABLES)
    os.makedirs(out, exist_ok=True)
    cols = {}
    files = {}
    counts = {}
    create = None
    with open(src, encoding='utf-8', errors='replace') as f:
        for line in f:
            if line.startswith('CREATE TABLE `'):
                t = line.split('`')[1]
                create = t if t in want else None
                if create:
                    cols[create] = []
                continue
            if create:
                m = re.match(r'\s+`([^`]+)`', line)
                if m:
                    cols[create].append(m.group(1))
                elif line.startswith(')'):
                    create = None
                continue
            if line.startswith('INSERT INTO `'):
                t = line.split('`')[1]
                if t not in want:
                    continue
                if t not in files:
                    files[t] = open(os.path.join(out, t + '.tsv'), 'w', encoding='utf-8', newline='\n')
                    files[t].write('\t'.join(cols.get(t, [])) + '\n')
                    counts[t] = 0
                i = line.index('VALUES') + 6
                while line[i] != '(':
                    i += 1
                for row in parse_values(line, i):
                    files[t].write('\t'.join(row) + '\n')
                    counts[t] += 1
    for t, fh in files.items():
        fh.close()
    for t in sorted(counts):
        print('%-28s %8d rows' % (t, counts[t]))
    missing = want - set(counts)
    if missing:
        print('no rows / not in dump:', ', '.join(sorted(missing)))


if __name__ == '__main__':
    main()
