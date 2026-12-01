"""Generates sql/world/2026_12_01_01_arpg_quest_chain_rewards.sql (change m14-quest-chain-rewards, owner 2026-12-01:
"any chain of 3+ quests gives Blue rewards at the end (of our cool blank bases) ... each zone that is 80+ has a quest chain
that ends with a level appropriate Purple ... no exclusivity - any class can do them. Dailies, professions quests and the
like stay as-is.").

A chain = quests linked by PrevQuestID (> 0), NextQuestID and RewardNextQuest INSIDE ONE ZONE (QuestSortID), so a zone's
chain ends in the zone and is not swallowed by the breadcrumb into the next zone. A chain end = no quest of its zone follows
it and the longest same-zone path leading to it holds MIN_CHAIN+ quests not already counted for another chain end (a
quest counts once: branches off one trunk do not each pay out; longest chains are claimed first). Left out: dailies/weeklies, repeatables, class quests,
profession quests, quests not filed under a zone (QuestSortID <= 0), PvP and raid quests, deprecated/unused ones.
Quality: blue (3); in zones whose range starts at EPIC_ZONE_MIN+ the longest chain per faction is epic (4).
The game reads only quest_id + quality (+ zone_id for the level cap); the rest is for people reading the table.
Usage: py -I gen_quest_chain_rewards.py
"""
import collections
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
OUT = os.path.join(HERE, '..', 'world', '2026_12_01_01_arpg_quest_chain_rewards.sql')

MIN_CHAIN = 5          # own quests in a chain (owner 2026-12-01: "3+", then "at least 5 quests long, otherwise keep white/green")
EPIC_ZONE_MIN = 81     # zone range starts here or above -> its longest chain per faction is epic (owner: "80+" zones)
DAILY, WEEKLY = 0x1000, 0x8000
REPEATABLE = 0x1       # quest_template_addon.SpecialFlags
SKIP_INFO = {41, 62, 88, 89}   # QuestInfoID: PvP, raid, raid 10, raid 25
SKIP_TITLE = ('DEPRECATED', 'DEPRICATED', 'UNUSED', 'ZZOLD', '[PH]', 'NYI', 'TEST ')
ALLIANCE = sum(1 << (r - 1) for r in (1, 3, 4, 7, 11, 22, 25))
HORDE = sum(1 << (r - 1) for r in (2, 5, 6, 8, 9, 10, 26))
HINT = {3: 'Chain reward: a Blue item at your level.', 4: 'Chain reward: an Epic item at your level.'}


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, check=True).stdout
    return [line.split('\t') for line in out.splitlines() if line]


def faction(races):
    a, h = races & ALLIANCE, races & HORDE
    if races == 0 or (a and h) or not (a or h):
        return 'both'
    return 'alliance' if a else 'horde'


def main():
    rows = q("""SELECT t.ID, t.QuestLevel, t.MinLevel, t.QuestSortID, t.QuestInfoID, t.Flags, t.RewardNextQuest,
                       IFNULL(a.PrevQuestID,0), IFNULL(a.NextQuestID,0), IFNULL(a.AllowableClasses,0),
                       IFNULL(a.RequiredSkillID,0), IFNULL(a.SpecialFlags,0), t.AllowableRaces, t.LogTitle
                FROM quest_template t LEFT JOIN quest_template_addon a ON a.ID = t.ID""")
    Q = {}
    for r in rows:
        Q[int(r[0])] = dict(id=int(r[0]), qlvl=int(r[1]), minl=int(r[2]), sort=int(r[3]), info=int(r[4]), flags=int(r[5]),
                            rnext=int(r[6]), prev=int(r[7]), next=int(r[8]), cls=int(r[9]), skill=int(r[10]),
                            sflags=int(r[11]), races=int(r[12]), title=r[13])
    zones = {int(r[0]): (int(r[1]), int(r[2])) for r in q('SELECT zone_id, min_level, max_level FROM arpg_zone_level')}

    succ, pred = collections.defaultdict(set), collections.defaultdict(set)

    def edge(a, b):
        if a in Q and b in Q and a != b and Q[a]['sort'] == Q[b]['sort']:
            succ[a].add(b)
            pred[b].add(a)
    for x in Q.values():
        if x['prev'] > 0:
            edge(x['prev'], x['id'])
        if x['next'] > 0:
            edge(x['id'], x['next'])
        if x['rnext'] > 0:
            edge(x['id'], x['rnext'])

    sys.setrecursionlimit(100000)
    depth = {}

    def d(qid, stack=frozenset()):
        if qid in depth:
            return depth[qid]
        best = 1
        for p in pred[qid]:
            if p not in stack:
                best = max(best, d(p, stack | {qid}) + 1)
        depth[qid] = best
        return best

    def skipped(x):
        t = x['title'].upper()
        return (x['flags'] & (DAILY | WEEKLY) or x['sflags'] & REPEATABLE or x['cls'] or x['skill'] or x['sort'] <= 0
                or x['info'] in SKIP_INFO or any(m in t for m in SKIP_TITLE) or x['sort'] not in zones)

    cands = [x for x in Q.values() if not skipped(x) and not succ[x['id']] and d(x['id']) >= MIN_CHAIN]
    cands.sort(key=lambda x: (-depth[x['id']], x['id']))
    claimed, own, ends = set(), {}, []
    for x in cands:
        path, cur = [x['id']], x['id']   # the longest path back from the end
        while True:
            ps = [p for p in pred[cur] if p not in path]
            if not ps:
                break
            cur = max(ps, key=lambda p: (depth.get(p, d(p)), -p))
            path.append(cur)
        mine = [p for p in path if p not in claimed]
        if len(mine) >= MIN_CHAIN:
            claimed.update(mine)
            own[x['id']] = len(mine)
            ends.append(x)
    quality = {x['id']: 3 for x in ends}

    by_zone = collections.defaultdict(list)
    for x in ends:
        by_zone[x['sort']].append(x)
    capstones = 0
    for z, xs in by_zone.items():
        if zones[z][0] < EPIC_ZONE_MIN:
            continue
        for side in ('alliance', 'horde'):
            pool = [x for x in xs if faction(x['races']) in (side, 'both')]
            if pool:
                best = max(pool, key=lambda x: (own[x['id']], x['qlvl'], x['id']))
                if quality[best['id']] != 4:
                    capstones += 1
                quality[best['id']] = 4

    def esc(s):
        return s.replace('\\', '\\\\').replace("'", "\\'").replace('\n', '\\n')

    lines = [
        '-- m14-quest-chain-rewards (owner 2026-12-01): the last quest of a 5+ chain in a zone gives a scaled blank (blue;',
        '-- epic for the longest chain per faction of zones starting above 80). GENERATED by sql/tools/gen_quest_chain_rewards.py',
        '-- - edit the generator, or edit rows by hand (quality 3 = blue, 4 = epic; delete a row = no chain reward).',
        'CREATE TABLE IF NOT EXISTS `arpg_quest_chain_reward` (',
        '  `quest_id`     INT UNSIGNED     NOT NULL,',
        '  `zone_id`      INT UNSIGNED     NOT NULL COMMENT \'QuestSortID: the reward level is capped at this zone\'\'s max level\',',
        '  `quality`      TINYINT UNSIGNED NOT NULL DEFAULT 3 COMMENT \'3 blue, 4 epic\',',
        '  `chain_length` SMALLINT UNSIGNED NOT NULL DEFAULT 0,',
        '  `faction`      VARCHAR(8)       NOT NULL DEFAULT \'both\',',
        '  `title`        VARCHAR(120)     NOT NULL DEFAULT \'\',',
        '  PRIMARY KEY (`quest_id`)',
        ') ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;',
        '',
        '-- Undo the quest text hint of a previous run before the table is rebuilt (idempotent).',
    ]
    for qual, text in HINT.items():
        for brk in ('$B$B', '\n\n'):   # '\n\n' = the first version (2026-12-01); quest text uses $B for a line break
            h = esc(brk + text)
            lines.append("UPDATE `quest_template` SET `QuestDescription` = REPLACE(`QuestDescription`, '%s', '') "
                         "WHERE `QuestDescription` LIKE '%%Chain reward:%%';" % h)
            lines.append("UPDATE `quest_offer_reward` SET `RewardText` = REPLACE(`RewardText`, '%s', '') "
                         "WHERE `RewardText` LIKE '%%Chain reward:%%';" % h)
    lines += ['', 'DELETE FROM `arpg_quest_chain_reward`;']
    vals = []
    for x in sorted(ends, key=lambda x: (x['sort'], x['id'])):
        vals.append("(%d, %d, %d, %d, '%s', '%s')" % (x['id'], x['sort'], quality[x['id']], own[x['id']],
                                                       faction(x['races']), esc(x['title'][:120])))
    for i in range(0, len(vals), 200):
        lines.append('INSERT INTO `arpg_quest_chain_reward` (`quest_id`, `zone_id`, `quality`, `chain_length`, `faction`, `title`) VALUES')
        lines.append(',\n'.join(vals[i:i + 200]) + ';')
    lines += ['', '-- The hint in the quest text (accept and turn-in), so players know which quests pay out.']
    for qual, text in HINT.items():
        h = esc('$B$B' + text)
        lines.append("UPDATE `quest_template` t JOIN `arpg_quest_chain_reward` r ON r.`quest_id` = t.`ID` AND r.`quality` = %d "
                     "SET t.`QuestDescription` = CONCAT(IFNULL(t.`QuestDescription`, ''), '%s');" % (qual, h))
        lines.append("UPDATE `quest_offer_reward` t JOIN `arpg_quest_chain_reward` r ON r.`quest_id` = t.`ID` AND r.`quality` = %d "
                     "SET t.`RewardText` = CONCAT(IFNULL(t.`RewardText`, ''), '%s');" % (qual, h))
    open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    n4 = sum(1 for v in quality.values() if v == 4)
    print('chain ends %d (blue %d, epic %d) in %d zones -> %s' % (len(ends), len(ends) - n4, n4, len(by_zone), OUT))


if __name__ == '__main__':
    main()
