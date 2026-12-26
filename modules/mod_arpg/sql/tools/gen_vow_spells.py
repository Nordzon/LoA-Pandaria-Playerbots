"""Generates the Vow spells (change m17-vows, owner 2026-12-03: "add new buff icons with real correct values - the current
ones seem copies of existing buffs/debuffs and the strings are the same as the original spells").

1. One buff per Vow (arpg_vow.spell = 910100 + id): name = the Vow, tooltip = its boon and price, icon = arpg_vow.icon,
   permanent, can't be cancelled, survives death. Effects: one aura per aura*_spell of the Vow (aura type and misc value
   copied from that template spell's first effect, base points = our amount; the server sets the live amount from arpg_vow
   again), or a dummy aura when the Vow has none (lines only, e.g. Bloodbound).
2. EXTRA: other spells the Vows use (e.g. Tumbler's Burst, the speed buff after a roll): same recipe, own duration.

Spell ids 910000-919999 are ours: the core does not mark them server-side only (SpellMgr, // ARPG: m17), so their auras
reach the client, which knows them from the client patch.

Writes
  sql/world/2026_12_03_06_arpg_vow_spells.sql   server: spell_dbc, spellmisc_dbc, spelleffect_dbc rows
  arpg/client-patch/vow_spells.json             client: whole Spell / SpellMisc / SpellEffect records (build-client-patch.py)
Templates are read from the server's DBC copies (Blizzard's 5.4.8 files). Usage: py -I gen_vow_spells.py
Afterwards: apply the SQL, rebuild the client patch (build-client-patch.py --install, client closed), restart the world.
How-to for new Vows: .claude/skills/add-vow/SKILL.md.
"""
import json
import os
import struct
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MYSQL = r'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
CNF = os.path.join(ROOT, 'arpg', 'scripts', 'mysql.local.cnf')
DBC = r'D:\WoWMoPProject\ServerData\data\dbc'
OUT_SQL = os.path.join(HERE, '..', 'world', '2026_12_03_06_arpg_vow_spells.sql')
OUT_JSON = os.path.join(ROOT, 'arpg', 'client-patch', 'vow_spells.json')

TEMPLATE_SPELL = 33779          # Twin Spire Blessing: a plain self buff; its Spell / SpellMisc rows are the base
DUMMY_AURA = 4                  # SPELL_AURA_DUMMY
ATTR0_CANT_CANCEL = 0x80000000
ATTR3_DEATH_PERSISTENT = 0x00100000
DURATION_PERMANENT = 21

# Other spells the Vows use. aura_template: a client spell whose first effect gives the aura type + misc value.
# duration: SpellDuration.dbc index (27 = 3 s, 21 = permanent).
EXTRA = [
    {'id': 910120, 'name': "Tumbler's Burst", 'tooltip': 'Movement speed increased by 40%.', 'icon': 516,
     'effects': [(2379, 40)], 'duration': 27, 'permanent': False},   # 2379 Speed: run speed %
    {'id': 910121, 'name': 'Overflow Shield', 'tooltip': 'Absorbs damage (overhealing from an Overflow Vow).', 'icon': 566,
     'effects': [(3288, 1)], 'duration': 1, 'permanent': False},     # 3288 Moss Hide: absorb all schools; 1 = 10 s
    # m52 Uniques: buff icons (dummy: the damage bonus is server code) and haste (26297 Berserking: attack + cast speed).
    {'id': 910500, 'name': 'Near Miss', 'tooltip': 'You dodged a ground skill: damage dealt increased.', 'icon_of': 5277,
     'effects': [(None, 0)], 'duration': 1, 'permanent': False},
    {'id': 910501, 'name': 'The Long Hunt', 'tooltip': 'Damage dealt increased by your recent kills.', 'icon_of': 3045,
     'effects': [(None, 0)], 'duration': 1, 'permanent': False},
    {'id': 910502, 'name': 'Stolen Time', 'tooltip': 'Attack and casting speed increased.', 'icon_of': 80353,
     'effects': [(26297, 20)], 'duration': 1, 'permanent': False},
]

# m17b Spellstride: "cast while moving" (aura 330) only affects spells of the aura spell's own class family, so there is one
# helper buff per class (910150 + class id), family from an existing SpellClassOptions row, effect class mask all ones.
# class id: (family, SpellClassOptions row of that family)
CLASS_FAMILY = {1: (4, 10), 2: (10, 9), 3: (9, 12), 4: (8, 4), 5: (6, 3), 6: (15, 4424), 7: (11, 22), 8: (3, 1),
                9: (5, 20), 10: (53, 13422), 11: (7, 14)}
CLASS_NAMES = {1: 'Warrior', 2: 'Paladin', 3: 'Hunter', 4: 'Rogue', 5: 'Priest', 6: 'Death Knight', 7: 'Shaman', 8: 'Mage',
               9: 'Warlock', 10: 'Monk', 11: 'Druid'}
for cls, (fam, opt) in CLASS_FAMILY.items():
    EXTRA.append({'id': 910150 + cls, 'name': 'Spellstride', 'tooltip': 'You can cast while moving.', 'icon': 4781,
                  'effects': [(79206, 100)], 'duration': 21, 'permanent': True, 'class_options': opt, 'all_mask': True,
                  'comment': 'Spellstride ' + CLASS_NAMES[cls]})


def q(sql):
    out = subprocess.run([MYSQL, '--defaults-extra-file=' + CNF, '-D', 'world', '-B', '-N', '-e', sql],
                         capture_output=True, text=True, check=True).stdout
    return [line.split('\t') for line in out.splitlines() if line]


def read(name):
    d = open(os.path.join(DBC, name), 'rb').read()
    magic, n, f, sz, ssz = struct.unpack('<4s4I', d[:20])
    return [list(struct.unpack_from('<%dI' % f, d, 20 + i * sz)) for i in range(n)]


def sql_str(s):
    return "'" + s.replace("\\", "\\\\").replace("'", "''") + "'"


spell_by_id = {r[0]: r for r in read('Spell.dbc')}
misc_by_id = {r[0]: r for r in read('SpellMisc.dbc')}
effects_of = {}
for r in read('SpellEffect.dbc'):
    effects_of.setdefault(r[27], []).append(r)

tpl_spell = spell_by_id[TEMPLATE_SPELL]
tpl_misc = misc_by_id[tpl_spell[24]]
tpl_eff = sorted(effects_of[TEMPLATE_SPELL], key=lambda r: r[28])[0]

sql = ['-- Generated by modules/mod_arpg/sql/tools/gen_vow_spells.py (m17-vows): the Vow spells. Idempotent.',
       '-- Server side of the custom spells; the client gets the same records from the client patch (vow_spells.json).']
client = {'spell': [], 'misc': [], 'effect': []}
ids = []


AURA_POWER_COST_PCT = 72          # SPELL_AURA_MOD_POWER_COST_SCHOOL_PCT: MiscValueB = mask of power types (1 << POWER_*)
ALL_SPENT_POWERS = 1 | 2 | 4 | 8 | 64   # mana, rage, focus, energy, runic power (runes have no cost percent)


def aura_of(template_spell, amount=0):
    """(aura, misc, miscB) of the template's first effect. m17b: a power-cost PRICE (amount > 0) covers every spent
    power, so Death Knights pay runic power and Rogues energy; a power-cost boon keeps the template's mask (83511: mana)."""
    e = sorted(effects_of[template_spell], key=lambda r: r[28])[0]
    misc_b = e[14]
    if e[4] == AURA_POWER_COST_PCT and amount > 0:
        misc_b = ALL_SPENT_POWERS
    return e[4], e[13], misc_b


def emit(sid, name, desc, tooltip, icon, effects, duration, permanent, class_options=0, all_mask=False, comment=None):
    """effects: [(aura, misc, miscB, amount)]; class_options: SpellClassOptions row (class family), all_mask: the effects
    affect every spell of that family (EffectSpellClassMask A-D all ones)."""
    ids.append(sid)
    srow = list(tpl_spell)
    srow[0] = sid
    srow[24] = sid                      # SpellMiscId: same number as the spell
    for k in (5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23):
        srow[k] = 0                     # no rune cost, missile, scaling, cooldowns, requirements ... from the template
    srow[14] = class_options
    mask = 0xFFFFFFFF if all_mask else 0
    client['spell'].append({'row': srow, 'name': name, 'rank': '', 'desc': desc, 'tooltip': tooltip})
    mrow = list(tpl_misc)
    mrow[0] = sid
    if permanent:
        mrow[3] |= ATTR0_CANT_CANCEL
        mrow[6] |= ATTR3_DEATH_PERSISTENT
    mrow[18] = duration
    mrow[23] = icon
    mrow[24] = 0
    client['misc'].append({'row': mrow})
    for idx, (aura, misc, misc_b, amount) in enumerate(effects):
        erow = list(tpl_eff)
        erow[0] = sid * 10 + idx
        erow[2] = 6                     # SPELL_EFFECT_APPLY_AURA
        erow[4] = aura
        erow[6] = amount & 0xFFFFFFFF
        erow[13] = misc
        erow[14] = misc_b
        for k in (19, 20, 21, 22):      # EffectSpellClassMask A-D
            erow[k] = mask
        erow[25] = 1                    # TARGET_UNIT_CASTER
        erow[26] = 0
        erow[27] = sid
        erow[28] = idx
        client['effect'].append({'row': erow})
    sql.append("DELETE FROM `spell_dbc` WHERE `Id` = %d;" % sid)
    sql.append("INSERT INTO `spell_dbc` (`Id`, `SpellAuraOptionsId`, `SpellCastingRequirementsId`, `SpellCategoriesId`, "
               "`SpellClassOptionsId`, `SpellEquippedItemsId`, `SpellLevelsId`, `SpellTargetRestrictionsId`, `SpellInterruptsId`, "
               "`SpellMiscId`, `Comment`) VALUES (%d, 0, 0, 0, %d, 0, 0, 0, 0, %d, %s);" % (sid, class_options, sid,
                                                                             sql_str('mod_arpg Vow: ' + (comment or name))))
    sql.append("DELETE FROM `spellmisc_dbc` WHERE `Id` = %d;" % sid)
    sql.append("INSERT INTO `spellmisc_dbc` (`Id`, `Attributes`, `AttributesEx`, `AttributesEx2`, `AttributesEx3`, `AttributesEx4`, "
               "`AttributesEx5`, `AttributesEx6`, `AttributesEx7`, `AttributesEx8`, `AttributesEx9`, `AttributesEx10`, `AttributesEx11`, "
               "`AttributesEx12`, `AttributesEx13`, `CastingTimeIndex`, `DurationIndex`, `RangeIndex`, `SchoolMask`, `Comment`) VALUES "
               "(%d, %s, 1, %d, 1, %d, %s);" % (sid, ', '.join(str(x) for x in mrow[3:17]), duration, mrow[25],
                                                sql_str('mod_arpg Vow: ' + name)))
    sql.append("DELETE FROM `spelleffect_dbc` WHERE `EffectSpellId` = %d;" % sid)
    for idx, (aura, misc, misc_b, amount) in enumerate(effects):
        sql.append("INSERT INTO `spelleffect_dbc` (`Id`, `Effect`, `EffectValueMultiplier`, `EffectApplyAuraName`, `EffectAplitude`, "
                   "`EffectBasePoints`, `EffectBonusMultiplier`, `EffectDamageMultiplier`, `EffectChainTarget`, `EffectDieSides`, "
                   "`EffectMechanic`, `EffectMiscValue`, `EffectMiscValueB`, `EffectRadiusIndex`, `EffectRadiusIndexMax`, "
                   "`EffectRealPointsPerLevel`, `EffectSpellClassMaskA`, `EffectSpellClassMaskB`, `EffectSpellClassMaskC`, "
                   "`EffectSpellClassMaskD`, `EffectTriggerSpell`, `EffectImplicitTargetA`, `EffectImplicitTargetB`, `EffectSpellId`, "
                   "`EffectIndex`, `EffectAttributes`) VALUES (%d, 6, 0, %d, 0, %d, 0, 0, 0, 0, 0, %d, %d, 0, 0, 0, %d, %d, %d, %d, 0, 1, 0, %d, %d, 0);"
                   % (sid * 10 + idx, aura, amount, misc, misc_b, mask, mask, mask, mask, sid, idx))


for v in q("SELECT id, name, boon, price, aura1_spell, aura1_amount, aura2_spell, aura2_amount, aura3_spell, aura3_amount, "
           "icon, spell FROM arpg_vow ORDER BY id"):
    vid, name, boon, price = int(v[0]), v[1], v[2], v[3]
    icon, sid = int(v[10]), int(v[11])
    if not sid:
        continue
    effects = []
    for i in range(3):
        tspell, amount = int(v[4 + i * 2]), int(v[5 + i * 2])
        if tspell:
            effects.append(aura_of(tspell, amount) + (amount,))
    if not effects:
        effects.append((DUMMY_AURA, 0, 0, 0))
    emit(sid, name, 'Vow: %s. Price: %s.' % (boon, price), '%s. Price: %s.' % (boon[0].upper() + boon[1:], price), icon,
         effects, DURATION_PERMANENT, True)

for x in EXTRA:
    effects = [(aura_of(t, amount) if t else (DUMMY_AURA, 0, 0)) + (amount,) for t, amount in x['effects']]
    icon = x['icon'] if 'icon' in x else misc_by_id[spell_by_id[x['icon_of']][24]][23]
    emit(x['id'], x['name'], x['tooltip'], x['tooltip'], icon, effects, x['duration'], x['permanent'],
         x.get('class_options', 0), x.get('all_mask', False), x.get('comment'))

open(OUT_SQL, 'w', encoding='utf-8', newline='\n').write('\n'.join(sql) + '\n')
json.dump(client, open(OUT_JSON, 'w', encoding='utf-8'), indent=1)
print('vow spells:', ids)
print('wrote', OUT_SQL, 'and', OUT_JSON)
