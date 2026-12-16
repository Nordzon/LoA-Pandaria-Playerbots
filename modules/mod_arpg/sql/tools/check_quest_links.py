"""Quest link checks the audit does not do (fix-quests skill, section 1). Read-only: world DB + TDB TSVs.

  py -I modules/mod_arpg/sql/tools/check_quest_links.py [tdb|locked|chain]   (default: all three)

tdb    : TDB starter / ender links missing here although the NPC / object is spawned and the quest's other side is live
         (offered quests without our hand-in, hand-ins without our starter). Hostile "starters" are usually script summons.
locked : offered quests whose PrevQuestID is cut or reachable nowhere (no starter, no item start, no push, no auto-accept).
chain  : RewardNextQuest follow-ups with no starter anywhere (Player::GetNextQuest only pushes them when the NPC that took
         the previous quest also starts the next one): link the previous quest's ender as starter (pass 14 rule).
"""
import csv
import subprocess
import sys

MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = r'D:\WoWMoPProject\LoA-Pandaria-Playerbots\arpg\scripts\mysql.local.cnf'
TDB = r'D:\WoWMoPProject\ServerData\reference\tdb1210\tables'
CUT = r'D:\WoWMoPProject\LoA-Pandaria-Playerbots\modules\mod_arpg\sql\tools\quest_cut_ids.txt'


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, 'world', '-N', '-B', '-e', sql],
                         capture_output=True, text=True).stdout
    return [line.split('\t') for line in out.splitlines() if line]


cut = set(int(x) for x in open(CUT) if x.strip().isdigit())
quests = {int(r[0]): (int(r[1]), r[2]) for r in q('SELECT ID, Flags, LogTitle FROM quest_template')}


def live(kind):
    return set(int(r[0]) for r in q(
        'SELECT s.quest FROM creature_quest%s s JOIN creature c ON c.id = s.id '
        'UNION SELECT s.quest FROM gameobject_quest%s s JOIN gameobject g ON g.id = s.id' % (kind, kind)))


def skip(qid):
    fl, title = quests.get(qid, (0, '?'))
    return qid in cut or qid not in quests or fl & 0x4000 or fl & 0x400 or 'UNUSED' in title or title.startswith('[')


def check_tdb():
    have = {'starter': live('starter'), 'ender': live('ender')}
    for src, table in (('creature', 'creature'), ('gameobject', 'gameobject')):
        spawned = set(r[0] for r in q('SELECT DISTINCT id FROM %s' % table))
        for kind, other in (('starter', 'ender'), ('ender', 'starter')):
            for row in csv.reader(open(TDB + '\\%s_quest%s.tsv' % (src, kind), encoding='utf8'), delimiter='\t'):
                if not row[0].isdigit():
                    continue
                who, qid = row[0], int(row[1])
                if qid in have[kind] or qid not in have[other] or who not in spawned or skip(qid):
                    continue
                print('tdb   %-10s %-7s %6s %6d %s' % (src, kind, who, qid, quests[qid][1]))


def check_locked():
    offered = live('starter')
    reach = set(offered)
    reach |= set(int(r[0]) for r in q('SELECT RewardNextQuest FROM quest_template WHERE RewardNextQuest > 0'))
    reach |= set(int(r[0]) for r in q('SELECT NextQuestID FROM quest_template_addon WHERE NextQuestID > 0'))
    reach |= set(int(r[0]) for r in q('SELECT startquest FROM item_template WHERE startquest > 0'))
    reach |= set(int(r[0]) for r in q('SELECT ID FROM quest_template WHERE Flags & 0x80000'))
    for r in q('SELECT ID, PrevQuestID FROM quest_template_addon WHERE PrevQuestID > 0'):
        qid, prev = int(r[0]), int(r[1])
        if qid not in offered or skip(qid):
            continue
        if prev in cut or prev not in reach:
            why = 'cut' if prev in cut else ('missing' if prev not in quests else 'not offered')
            print('lock  %6d %s <- %6d %s (%s)' % (qid, quests[qid][1], prev, quests.get(prev, (0, '?'))[1], why))


def check_chain():
    for r in q("""SELECT p.ID, n.ID, (SELECT GROUP_CONCAT(e.id) FROM creature_questender e JOIN creature c ON c.id = e.id
                    WHERE e.quest = p.ID) FROM quest_template p JOIN quest_template n ON n.ID = p.RewardNextQuest
                  WHERE EXISTS (SELECT 1 FROM creature_queststarter s JOIN creature c ON c.id = s.id WHERE s.quest = p.ID)
                    AND NOT EXISTS (SELECT 1 FROM creature_queststarter s WHERE s.quest = n.ID)
                    AND NOT EXISTS (SELECT 1 FROM gameobject_queststarter s WHERE s.quest = n.ID)"""):
        prev, nxt, ender = int(r[0]), int(r[1]), r[2]
        if skip(nxt) or ender == 'NULL':
            continue
        print('chain %6d %s -> %6d %s (previous ender %s)' % (prev, quests[prev][1], nxt, quests[nxt][1], ender))


which = sys.argv[1:] or ['tdb', 'locked', 'chain']
for name in which:
    {'tdb': check_tdb, 'locked': check_locked, 'chain': check_chain}[name]()
