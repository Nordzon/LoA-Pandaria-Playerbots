"""Quest audit (change q4-pandaria-quests, owner 2026-12-09: "look for quests and scripts we're missing, mostly Pandaria").
Reads the world DB and the server DBCs; changes nothing. For every quest of the chosen zones (QuestSortID) it checks that
  - someone can start it: a spawned creature / object starter, or an item that starts it;
  - someone can end it: a spawned creature / object ender (or auto-complete flags);
  - every objective can be reached:
      monster (type 0): the creature, or one giving kill credit for it, is spawned / summoned (spell, SmartAI, summon group,
                        vehicle accessory; a summoning spell only counts if something casts it - pass 33) - or a
                        spell gives the credit and that spell has a source;
      item (type 1):    a loot table, a spell that creates it, a vendor, the quest's own source item, or an item container;
      object (type 2):  spawned or summoned.
Writes docs/PANDARIA-QUEST-AUDIT.md (default) - one line per problem, grouped by zone.
Run: py -I modules/mod_arpg/sql/tools/audit_quests.py [--zones 5785,5805,...] [--out path] [--loose]
     --loose: count a creature as summoned when any spell summons it, cast or not (the check before pass 33).
"""
import collections
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
DBC = r'D:\WoWMoPProject\ServerData\data\dbc'
PANDARIA = {5736: 'The Wandering Isle', 5785: 'The Jade Forest', 5805: 'Valley of the Four Winds', 5840: 'Vale of Eternal Blossoms',
            5841: 'Kun-Lai Summit', 5842: 'Townlong Steppes', 6134: 'Krasarang Wilds', 6138: 'Dread Wastes',
            6006: 'The Veiled Stair', 5981: 'Shrine (5981)', 6081: 'Peak of Serenity', 6507: 'Isle of Thunder',
            6661: 'Isle of Giants', 6757: 'Timeless Isle'}


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, check=True, encoding='utf-8', errors='replace').stdout
    return [line.split('\t') for line in out.splitlines() if line]


def ints(sql):
    return {int(r[0]) for r in q(sql) if r[0] not in ('NULL', '')}


def read(name):
    d = open(os.path.join(DBC, name), 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    return [struct.unpack_from('<%dI' % f, d, 20 + i * sz) for i in range(n)]


# Old-world leveling zones (q6-classic-quests): QuestSortID -> name. `--classic` audits these into docs/CLASSIC-QUEST-AUDIT.md.
CLASSIC = {1: 'Dun Morogh', 3: 'Badlands', 4: 'Blasted Lands', 8: 'Swamp of Sorrows', 10: 'Duskwood', 11: 'Wetlands',
           12: 'Elwynn Forest', 14: 'Durotar', 15: 'Dustwallow Marsh', 16: 'Azshara', 17: 'Northern Barrens', 28: 'Western Plaguelands',
           33: 'Stranglethorn Vale', 38: 'Loch Modan', 40: 'Westfall', 44: 'Redridge Mountains', 45: 'Arathi Highlands',
           46: 'Burning Steppes', 47: 'The Hinterlands', 51: 'Searing Gorge', 85: 'Tirisfal Glades', 130: 'Silverpine Forest',
           139: 'Eastern Plaguelands', 141: 'Teldrassil', 148: 'Darkshore', 215: 'Mulgore', 267: 'Hillsbrad Foothills',
           331: 'Ashenvale', 357: 'Feralas', 361: 'Felwood', 400: 'Thousand Needles', 405: 'Desolace', 406: 'Stonetalon Mountains',
           440: 'Tanaris', 490: "Un'Goro Crater", 618: 'Winterspring', 1377: 'Silithus', 3430: 'Eversong Woods', 3433: 'Ghostlands',
           3524: 'Azuremyst Isle', 3525: 'Bloodmyst Isle', 4709: 'Southern Barrens', 4714: 'Gilneas', 4720: 'The Lost Isles',
           4737: 'Kezan', 5287: 'The Cape of Stranglethorn', 5339: 'Northern Stranglethorn'}

OUTLAND = {3483: 'Hellfire Peninsula', 3521: 'Zangarmarsh', 3519: 'Terokkar Forest', 3518: 'Nagrand', 3522: "Blade's Edge Mountains",
           3523: 'Netherstorm', 3520: 'Shadowmoon Valley', 3703: 'Shattrath City'}
NORTHREND = {3537: 'Borean Tundra', 495: 'Howling Fjord', 65: 'Dragonblight', 394: 'Grizzly Hills', 66: "Zul'Drak",
             3711: 'Sholazar Basin', 67: 'The Storm Peaks', 210: 'Icecrown', 2817: 'Crystalsong Forest'}
CATA = {616: 'Mount Hyjal', 5146: "Vashj'ir", 4815: "Kelp'thar Forest", 4816: 'Abyssal Depths', 5144: 'Shimmering Expanse',
        5145: 'Abyssal Depths', 5042: 'Deepholm', 5034: 'Uldum', 4922: 'Twilight Highlands'}
# --classic / --outland / --northrend / --cata: zone set, report file, title (q6-classic-quests)
REGIONS = {'--classic': (CLASSIC, 'CLASSIC-QUEST-AUDIT.md', 'Old-world'), '--outland': (OUTLAND, 'OUTLAND-QUEST-AUDIT.md', 'Outland'),
           '--northrend': (NORTHREND, 'NORTHREND-QUEST-AUDIT.md', 'Northrend'), '--cata': (CATA, 'CATA-QUEST-AUDIT.md', 'Cataclysm zones')}


def main():
    zones = PANDARIA
    out_path = os.path.join(ROOT, 'docs', 'PANDARIA-QUEST-AUDIT.md')
    args = sys.argv[1:]
    if '--zones' in args:
        ids = [int(x) for x in args[args.index('--zones') + 1].split(',')]
        zones = {z: {**PANDARIA, **CLASSIC, **OUTLAND, **NORTHREND, **CATA}.get(z, 'zone %d' % z) for z in ids}
    region_title = 'Pandaria'
    for flag, (zs, fname, ttl) in REGIONS.items():
        if flag in args:
            zones, region_title = zs, ttl
            out_path = os.path.join(ROOT, 'docs', fname)
    if '--out' in args:
        out_path = args[args.index('--out') + 1]

    # --- spells (SpellEffect: 2 effect, 13 misc, 11 item type, 23 trigger, 27 spell id)
    summons_creature, summons_go, credit_spells, creates_item, triggers = set(), set(), collections.defaultdict(set), set(), {}
    quest_start_spells, quest_done_spells = collections.defaultdict(set), collections.defaultdict(set)
    summoned_by = {}   # creature -> spells summoning it (only spells with a source count, unless --loose)
    for e in read('SpellEffect.dbc'):
        eff, misc, spell = e[2], e[13], e[27]
        if eff in (28, 56, 41, 42, 112) and misc:
            summons_creature.add(misc)
            summoned_by.setdefault(misc, set()).add(spell)
        elif eff in (76, 104, 105, 106, 107, 50) and misc:
            summons_go.add(misc)
        elif eff in (90, 134) and misc:
            credit_spells[misc].add(spell)
        elif eff in (24, 34, 157, 66) and e[11]:  # 34 = change item (e.g. Vekh'nir Crystal -> Charged)
            creates_item.add(e[11])
        if eff == 150 and misc:
            quest_start_spells[misc].add(spell)
        if eff == 16 and misc:
            quest_done_spells[misc].add(spell)
        if eff in (64, 140, 141, 142) and e[23]:   # trigger spell / force cast (pass 33)
            triggers.setdefault(e[23], set()).add(spell)

    # --- what is spawned / summoned
    spawned_c = ints("SELECT DISTINCT id FROM creature")
    spawned_g = ints("SELECT DISTINCT id FROM gameobject")
    smart_summon_c = ints("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type IN (12, 36)")   # SUMMON, UPDATE_TEMPLATE (a spawned NPC turns into it)
    smart_summon_g = ints("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 50")
    group_summon = ints("SELECT DISTINCT entry FROM creature_summon_groups WHERE summonType = 0") | \
        ints("SELECT DISTINCT entry FROM creature_summon_groups WHERE summonType <> 1")
    accessory = ints("SELECT DISTINCT accessory_entry FROM vehicle_template_accessory") | \
        ints("SELECT DISTINCT accessory_entry FROM vehicle_accessory")
    script_summon_c = ints("SELECT DISTINCT datalong FROM event_scripts WHERE command = 10") | \
        ints("SELECT DISTINCT datalong FROM spell_scripts WHERE command = 10")   # SCRIPT_COMMAND_TEMP_SUMMON_CREATURE
    reachable_c = spawned_c | smart_summon_c | group_summon | accessory | summons_creature | script_summon_c
    reachable_g = spawned_g | smart_summon_g | summons_go
    credit_from = collections.defaultdict(set)   # objective creature -> creatures giving credit for it
    for r in q("SELECT entry, KillCredit1, KillCredit2 FROM creature_template WHERE KillCredit1 > 0 OR KillCredit2 > 0"):
        for k in r[1:]:
            if int(k):
                credit_from[int(k)].add(int(r[0]))
    scripted_c = ints("SELECT entry FROM creature_template WHERE ScriptName <> '' OR AIName <> ''")

    # --- spell sources: items, objects, SmartAI casts, spell scripts, creature spells, area triggers, other spells
    spell_src = ints("SELECT spellid_1 FROM item_template") | ints("SELECT spellid_2 FROM item_template") | \
        ints("SELECT spellid_3 FROM item_template") | ints("SELECT spellid_4 FROM item_template") | \
        ints("SELECT spellid_5 FROM item_template") | ints("SELECT action_param1 FROM smart_scripts WHERE action_type IN (11, 85, 86, 134)") | \
        ints("SELECT ABS(spell_id) FROM spell_script_names") | ints("SELECT data0 FROM gameobject_template WHERE type = 22") | \
        ints("SELECT data10 FROM gameobject_template WHERE type = 10") | ints("SELECT data3 FROM gameobject_template WHERE type = 6") | ints("SELECT spell_id FROM npc_spellclick_spells") | \
        ints("SELECT spell1 FROM creature_template") | ints("SELECT spell2 FROM creature_template") | \
        ints("SELECT spell3 FROM creature_template") | ints("SELECT spell4 FROM creature_template") | \
        ints("SELECT RewardSpell FROM quest_template") | ints("SELECT RewardDisplaySpell FROM quest_template")
    spell_src |= ints("SELECT spell FROM spell_area")   # pass 33: area auras (quest followers: Thousand Needles)
    spell_src |= {r[5] for r in read('ResearchProject.dbc')}   # archaeology: solving a project casts its spell (31291)
    spell_src |= ints("SELECT cast_spell FROM arpg_quest_spell_credit WHERE cast_spell > 0")   # pass 47: our credit rows cast it
    # pass 33: spell_scripts "cast spell" steps (command 15) chain too (Drakuru's bunny 50439 -> 50440 -> summon Drakuru)
    for r in q("SELECT id, datalong FROM spell_scripts WHERE command = 15"):
        triggers.setdefault(int(r[1]), set()).add(int(r[0]))
    for _ in range(3):   # a few levels: script cast -> trigger -> summon
        for t, parents in triggers.items():
            if parents & spell_src:
                spell_src.add(t)

    # --- item sources
    item_src = set()
    for table in ('creature_loot_template', 'gameobject_loot_template', 'item_loot_template', 'reference_loot_template',
                  'pickpocketing_loot_template', 'skinning_loot_template', 'fishing_loot_template', 'disenchant_loot_template',
                  'prospecting_loot_template', 'milling_loot_template', 'spell_loot_template'):
        item_src |= ints("SELECT DISTINCT item FROM %s" % table)
    item_src |= ints("SELECT RewardItem1 FROM quest_template UNION SELECT RewardItem2 FROM quest_template UNION SELECT RewardItem3 FROM quest_template UNION SELECT RewardItem4 FROM quest_template")   # rewards of other quests (pet-care dailies)
    # pass 35: choice rewards too (ICC Ashen Verdict rings: 24815 Choose Your Path -> A Change of Heart / Path of ...)
    item_src |= ints(" UNION ".join("SELECT RewardChoiceItemID%d FROM quest_template" % i for i in range(1, 7)))
    item_src |= ints("SELECT DISTINCT item FROM npc_vendor") | ints("SELECT StartItem FROM quest_template") | creates_item
    item_src |= ints("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 56")   # ADD_ITEM

    # --- quest ids named in C++ scripts (core + module): a quest started / ended there is "scripted", not missing
    import re
    cpp_ids = set()
    cpp_items = set()   # numbers on C++ lines that say "item" (StoreNewItem / AddItem / ITEM_* enums)
    # pass 33: only the core's scripts and our own module. modules/ also holds mod_playerbots, whose spell / NPC tables
    # matched hundreds of unrelated credit and spell ids, so real gaps were reported as "scripted" (Vashj'ir, Uldum, ...).
    for base in (os.path.join(ROOT, 'src', 'server', 'scripts'), os.path.join(ROOT, 'modules', 'mod_arpg', 'src')):
        for dirpath, _, files in os.walk(base):
            for fn in files:
                if fn.endswith(('.cpp', '.h')):
                    try:
                        text = open(os.path.join(dirpath, fn), encoding='utf-8', errors='replace').read()
                    except OSError:
                        continue
                    cpp_ids.update(int(x) for x in re.findall(r'\b(\d{4,6})\b', text))
                    for line in text.splitlines():
                        if 'item' in line.lower():
                            cpp_items.update(int(x) for x in re.findall(r'\b(\d{4,6})\b', line))
    # The core itself (src/server/game) credits a few quests (pet battles: KilledMonsterCredit(65356)); only its credit /
    # quest lines and our marked hooks count, the rest of the core is full of unrelated numbers.
    for dirpath, _, files in os.walk(os.path.join(ROOT, 'src', 'server', 'game')):
        for fn in files:
            if fn.endswith('.cpp'):
                for line in open(os.path.join(dirpath, fn), encoding='utf-8', errors='replace'):
                    if 'KilledMonsterCredit' in line or 'CompleteQuest' in line or 'ARPG' in line:
                        cpp_ids.update(int(x) for x in re.findall(r'\b(\d{4,6})\b', line))
    item_src |= cpp_items   # q6 pass 8: Flanis' / Kagrosh's Pack, Elder Kuruti's Response, Scrapped Golems parts come from C++
    # pass 15: instance scripts turn the Horde quest NPC into the Alliance one (creature->UpdateEntry(NPC_X, ALLIANCE)):
    # the Alliance entry has no spawn of its own but is in the world (Uldaman, BRD, SFK, Hellfire dungeons, ...).
    npc_const, swap_refs = {}, set()
    for base in (os.path.join(ROOT, 'src', 'server', 'scripts'),):
        for dirpath, _, files in os.walk(base):
            for fn in files:
                if fn.endswith(('.cpp', '.h')):
                    text = open(os.path.join(dirpath, fn), encoding='utf-8', errors='replace').read()
                    for name, val in re.findall(r'\b(NPC_\w+)\s*=\s*(\d+)', text):
                        npc_const.setdefault(name, set()).add(int(val))
                    swap_refs.update(re.findall(r'UpdateEntry\(\s*(NPC_\w+|\d+)', text))
                    # pass 18: NPCs a script summons (Scholomance: Spirit of Lord Alexei Barov after the last boss)
                    swap_refs.update(re.findall(r'(?:SummonCreature|DoSummon)\(\s*(NPC_\w+|\d+)', text))
                    # pass 33: team ternaries, SummonCreature(team == ALLIANCE ? NPC_JAINA_OUTRO : NPC_SYLVANAS_OUTRO, ...)
                    for a, b in re.findall(r'(?:SummonCreature|DoSummon)\([^;?]*\?\s*(NPC_\w+)\s*:\s*(NPC_\w+)', text):
                        swap_refs.update((a, b))
    for ref in swap_refs:
        reachable_c |= {int(ref)} if ref.isdigit() else npc_const.get(ref, set())
    # pass 35: battlefields / battlegrounds spawn their own NPCs from C++ tables (Tol Barad's daily quest givers appear for
    # the side that holds the zone: BattlefieldTB.cpp SpawnCreature(RandomQuestgivers[...])). Every NPC_ constant there counts.
    for base in (os.path.join(ROOT, 'src', 'server', 'game', 'Battlefield'), os.path.join(ROOT, 'src', 'server', 'game', 'Battlegrounds')):
        for dirpath, _, files in os.walk(base):
            for fn in files:
                if fn.endswith(('.cpp', '.h')):
                    text = open(os.path.join(dirpath, fn), encoding='utf-8', errors='replace').read()
                    reachable_c |= {int(v) for _, v in re.findall(r'\b(NPC_\w+)\s*=\s*(\d+)', text)}
                    # Alterac Valley's creature table: { 12096, 1217, 55, 55 }, //Stormpike Quartermaster
                    reachable_c |= {int(v) for v in re.findall(r'\{\s*(\d{4,6})\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*\}', text)}
    if '--loose' not in args:
        # pass 33: a creature only some unsourced spell summons is not in the world (Vashj'ir / Uldum credit bunnies,
        # Pandaria story NPCs). --loose = the old check (any summoning spell counts).
        unsourced = {c for c, ss in summoned_by.items() if not (ss & (spell_src | cpp_ids))}
        reachable_c -= unsourced - spawned_c - smart_summon_c - group_summon - accessory - script_summon_c - {c for c in reachable_c if c in cpp_ids}
    smart_credit = ints("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 33")   # CALL_KILLEDMONSTER
    smart_credit |= ints("SELECT credit_entry FROM arpg_quest_spell_credit")   # q4: dummy quest spells (World/QuestCredit.cpp)
    smart_credit |= ints("SELECT plant_credit FROM arpg_farm_crop")   # q5: planting a crop (World/Farm.cpp)
    smart_credit |= ints("SELECT credit_entry FROM arpg_quest_area_credit")   # pass 2: entering an area (World/QuestCredit.cpp)
    smart_credit |= ints("SELECT credit_entry FROM arpg_quest_pass_credit")   # pass 2: flying through / past a spawn
    try:
        smart_credit |= ints("SELECT credit_entry FROM arpg_quest_kill_credit")   # pass 6: kills standing in for a vehicle scene
    except Exception:
        pass   # table comes with the pass-6 SQL
    smart_credit |= ints("SELECT credit_entry FROM arpg_quest_spell_near_credit")   # pass 2: a spell used near an NPC
    smart_credit |= {59985}   # q5: Arpg.Farm.TillCredit, Learn and Grow II "Soil Tilled"
    smart_quest = ints("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type IN (7, 15, 26)")   # ADD_QUEST, AREAEXPLOREDOREVENTHAPPENS, CALL_GROUPEVENTHAPPENS

    # --- quests
    zl = ','.join(str(z) for z in zones)
    quests = {int(r[0]): (int(r[1]), r[2], int(r[3])) for r in
              q("SELECT ID, QuestSortID, LogTitle, Flags FROM quest_template WHERE QuestSortID IN (%s)" % zl)}
    # Not real quests: tracking / unavailable flags, Blizzard's placeholder titles.
    skip_words = ('FLAG', 'NOT USED', '[DNT]', 'Reward Summary', 'Tracking', 'DEPRECATED', 'UNUSED', 'Test ', 'TEST', 'REUSE')
    quests = {k: v for k, v in quests.items() if not (v[2] & 0x400 or v[2] & 0x4000 or any(w in v[1] for w in skip_words))}
    disabled = ints("SELECT entry FROM disables WHERE sourceType = 1")
    c_start = collections.defaultdict(set)
    for r in q("SELECT quest, id FROM creature_queststarter"):
        c_start[int(r[0])].add(int(r[1]))
    g_start = collections.defaultdict(set)
    for r in q("SELECT quest, id FROM gameobject_queststarter"):
        g_start[int(r[0])].add(int(r[1]))
    i_start = collections.defaultdict(set)
    for r in q("SELECT startquest, entry FROM item_template WHERE startquest > 0"):
        i_start[int(r[0])].add(int(r[1]))
    c_end = collections.defaultdict(set)
    for r in q("SELECT quest, id FROM creature_questender"):
        c_end[int(r[0])].add(int(r[1]))
    g_end = collections.defaultdict(set)
    for r in q("SELECT quest, id FROM gameobject_questender"):
        g_end[int(r[0])].add(int(r[1]))
    objectives = collections.defaultdict(list)
    for r in q("SELECT QuestID, type, objectId, amount, description FROM quest_objective"):
        objectives[int(r[0])].append((int(r[1]), int(r[2]), int(r[3]), r[4] if len(r) > 4 else ''))
    cname = {int(r[0]): r[1] for r in q("SELECT entry, name FROM creature_template")}
    gname = {int(r[0]): r[1] for r in q("SELECT entry, name FROM gameobject_template")}
    iname = {int(r[0]): r[1] for r in q("SELECT entry, name FROM item_template")}

    problems = collections.defaultdict(list)   # zone -> lines (quests a player can get, or whose listed giver is missing)
    unoffered = collections.defaultdict(list)  # zone -> quests nobody offers (no giver listed at all: probably cut)
    cut_listed = collections.defaultdict(list)  # zone -> quests in quest_cut_ids.txt
    cut_file = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'quest_cut_ids.txt')
    cut_ids = set()
    if os.path.exists(cut_file):
        for l in open(cut_file, encoding='utf-8'):
            l = l.split('#')[0].strip()
            if l:
                cut_ids.add(int(l))
    counts = collections.Counter()
    for qid, (zone, title, flags) in sorted(quests.items()):
        if qid in disabled:
            continue
        issues = []
        starters = c_start[qid] | g_start[qid] | i_start[qid]
        startable = True
        by_spell = bool(quest_start_spells.get(qid, set()) & spell_src)
        scripted = qid in cpp_ids or qid in smart_quest
        if not (c_start[qid] & reachable_c or g_start[qid] & reachable_g or i_start[qid] or by_spell or (scripted and not starters)):
            startable = bool(starters)   # nobody listed at all = most likely a quest Blizzard cut (Wowhead: "no longer available")
            issues.append('no starter in the world' + (' (starters %s)' % ', '.join(
                cname.get(s, gname.get(s, str(s))) + ' %d' % s for s in sorted(starters)) if starters else ' (none listed)'))
            counts['starter'] += 1
        enders = c_end[qid] | g_end[qid]
        if not (c_end[qid] & reachable_c or g_end[qid] & reachable_g) and not (flags & 0x110000) and not (scripted and not enders):   # AUTO_COMPLETE / AUTO_SUBMIT (hand in from the log)
            issues.append('no ender in the world' + (' (enders %s)' % ', '.join(
                cname.get(s, gname.get(s, str(s))) + ' %d' % s for s in sorted(enders)) if enders else ' (none listed)'))
            counts['ender'] += 1
        for typ, obj, amount, desc in objectives[qid]:
            if typ == 0:
                if obj in reachable_c or credit_from[obj] & reachable_c or obj in smart_credit or obj in cpp_ids:
                    continue
                spells = credit_spells.get(obj, set())
                if spells & spell_src or spells & cpp_ids:
                    continue
                if spells:
                    issues.append('kill credit %s %d only from spell %s with no source (needs a script)' % (
                        cname.get(obj, '?'), obj, ', '.join(str(s) for s in sorted(spells))))
                    counts['credit_spell'] += 1
                else:
                    issues.append('monster %s %d: not spawned, no credit source%s' % (
                        cname.get(obj, '?'), obj, ' (has script)' if obj in scripted_c else ''))
                    counts['monster'] += 1
            elif typ == 1:
                if obj not in item_src:
                    issues.append('item %s %d: no source (loot / spell / vendor)' % (iname.get(obj, '?'), obj))
                    counts['item'] += 1
            elif typ == 2:
                if obj not in reachable_g:
                    issues.append('object %s %d: not spawned / summoned' % (gname.get(obj, '?'), obj))
                    counts['object'] += 1
        if issues:
            if qid in cut_ids:
                cut_listed[zone].append((qid, title))
            elif startable:
                problems[zone].append((qid, title, issues))
            else:
                unoffered[zone].append((qid, title))

    lines = ['# %s quest audit' % region_title, '',
             'Generated by `modules/mod_arpg/sql/tools/audit_quests.py` (change q4-pandaria-quests). Database only: a quest listed '
             'here cannot be started, finished or handed in with the data as it is (scripts in C++ are not read, so some '
             '"needs a script" lines may already work in game).', '',
             '| Problem | Count |', '| --- | --- |']
    for k, label in (('starter', 'no quest giver in the world'), ('ender', 'no hand-in in the world'),
                     ('monster', 'objective monster missing'), ('credit_spell', 'credit only from an unsourced spell'),
                     ('item', 'objective item without source'), ('object', 'objective object missing')):
        lines.append('| %s | %d |' % (label, counts[k]))
    total = sum(len(v) for v in problems.values())
    cut = sum(len(v) for v in unoffered.values())
    lines += ['', '**%d of %d quests can be (or should be) picked up but are broken** - listed by zone below. Another %d have no '
              'quest giver listed at all; spot checks on Wowhead say such quests were cut by Blizzard ("no longer available '
              'within the game"), so they are only counted at the end.' % (total, len(quests), cut), '']
    for zone in sorted(problems, key=lambda z: zones.get(z, str(z))):
        lines.append('## %s (%d)' % (zones.get(zone, zone), len(problems[zone])))
        lines.append('')
        for qid, title, issues in problems[zone]:
            lines.append('- **%d %s**: %s' % (qid, title, '; '.join(issues)))
        lines.append('')
    if cut_listed:
        lines += ['## Cut (in quest_cut_ids.txt: Wowhead "no longer available", or givers gone since Cataclysm)', '']
        for zone in sorted(cut_listed, key=lambda z: zones.get(z, str(z))):
            lines.append('- %s: %s' % (zones.get(zone, zone), ', '.join('%d %s' % (qid, title) for qid, title in cut_listed[zone])))
        lines.append('')
    lines += ['## Not offered (no quest giver listed: probably cut; check with wowhead_quests.py)', '']
    for zone in sorted(unoffered, key=lambda z: zones.get(z, str(z))):
        lines.append('- %s: %s' % (zones.get(zone, zone), ', '.join('%d %s' % (qid, title) for qid, title in unoffered[zone])))
    lines.append('')
    open(out_path, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
    print('quests %d, broken %d, not offered %d -> %s' % (len(quests), total, cut, out_path))
    for k, v in counts.items():
        print(' ', k, v)


if __name__ == '__main__':
    main()
