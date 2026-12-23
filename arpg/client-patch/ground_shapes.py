"""m43-ground-shapes: our own ground markers for the 5.4.8 client (red "move", orange "kick", six Lob pool colours).

Each marker is a copy of the client's flat, ground-projected circle (SPELLS\\Stranglethorn_DiamondMines_Circle_Effect_Solid_Red:
4 corners, 1 texture, no particles) with our texture, size and tint. Everything is generated; no art files are stored.
  SPELLS\\ARPG\\Shape_<shape>.blp                white fill + bright edge, see-through elsewhere (DXT5)
  SPELLS\\ARPG\\Shape_<index>.M2 / 00.skin       one per index (Core::ShapeArtIndex / PoolArtIndex)
  SpellVisualEffectName / Kit / Visual .db2     one row each per index, ids BASE + index
  Spell / SpellMisc rows 910300 + index         so a lookup by spell id finds the same art
distance() = Core::ShapeDistance (modules/mod_arpg/src/Core/GroundShapes.cpp). After changing either:
    py -I arpg/client-patch/ground_shapes.py --samples     # rewrites arpg/unittests/ground_shape_samples.inc, then run the unit tests
"""
import ctypes, glob, hashlib, math, os, struct, sys
from ctypes import wintypes

SHAPES = ['circle', 'cone', 'square', 'triangle', 'nova', 'checkers', 'x', 'spiral', 'lane', 'halfmoon', 'meteors']  # = Core::GroundShape
MODEL_SIZE = 20.0          # yd the models are drawn for: area trigger scale = size / MODEL_SIZE
BASE = 60000               # EffectName / Kit / Visual ids (stock ends below 45000) = Arpg.Mechanic.ShapeVisualBase
SPELL_BASE = 910300        # = Arpg.Mechanic.ShapeSpellBase
RED, ORANGE = (1.0, 0.06, 0.03), (1.0, 0.60, 0.0)
POOLS = [(0.25, 0.9, 0.1), (1.0, 0.3, 0.0), (0.25, 0.65, 1.0), (0.6, 0.15, 0.95), (1.0, 0.9, 0.35), (0.35, 0.45, 1.0)]  # Lob colour order
# drawn area in sizes: x0, x1 (forward), y half width, texture pixels
EXTENT = {'circle': (-.52, .52, .52, 512), 'cone': (-.03, 1.18, .40, 512), 'square': (-.6, .6, .6, 512), 'triangle': (-.43, .83, .73, 512),
          'nova': (-1.93, 1.93, 1.93, 1024), 'checkers': (-.52, .52, .52, 512), 'x': (-.85, .85, .85, 512), 'spiral': (-.57, .57, .57, 512),
          'lane': (-.03, 1.06, .13, 512), 'halfmoon': (-.03, .59, .59, 512), 'meteors': (-.52, .52, .52, 512)}
FILL, EDGE, EDGE_YD = 0.38, 1.0, 0.35   # opacity of the fill and the edge, edge width in yd at MODEL_SIZE
TEMPLATE = 'SPELLS\\Stranglethorn_DiamondMines_Circle_Effect_Solid_Red'
PI = math.pi


def _box(x, y, cx, cy, hx, hy, a=0.0):
    dx, dy = x - cx, y - cy
    qx, qy = abs(dx * math.cos(a) + dy * math.sin(a)) - hx, abs(-dx * math.sin(a) + dy * math.cos(a)) - hy
    return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0)


def _seg(x, y, ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    t = min(1, max(0, ((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy)))
    return math.hypot(x - ax - t * vx, y - ay - t * vy)


def _spiral_segments():
    out = []
    for arm in range(3):
        pts = []
        for i in range(13):
            r = 0.1 + 0.4 * i / 12
            a = 2 * PI * arm / 3 + r * 2 * (2 * PI / 3)
            pts.append((math.cos(a) * r, math.sin(a) * r))
        out += [p + q for p, q in zip(pts, pts[1:])]
    return out


_SPIRAL = _spiral_segments()
_METEORS = [(math.cos(i * 2.39996) * .375 * math.sqrt(i / 6), math.sin(i * 2.39996) * .375 * math.sqrt(i / 6)) for i in range(7)]


def distance(shape, x, y):
    """Signed distance to the outline for size 1 (negative = inside)."""
    if shape == 'circle':
        return math.hypot(x, y) - .5
    if shape == 'cone':
        return max(math.hypot(x, y) - 1.15, abs(y) * math.cos(PI / 10) - x * math.sin(PI / 10))
    if shape == 'square':
        return _box(x, y, 0, 0, .58, .58)
    if shape == 'triangle':
        return max(x * math.cos(PI + 2 * PI * i / 3) + y * math.sin(PI + 2 * PI * i / 3) - .4 for i in range(3))
    if shape == 'nova':
        r = math.hypot(x, y)
        return min(r - .22, abs(r - .45) - .07, abs(r - .9) - .07, abs(r - 1.35) - .1, abs(r - 1.8) - .1)
    if shape == 'checkers':
        return min(_box(x, y, (i - 2) * .2, (j - 2) * .2, .095, .095) for i in range(5) for j in range(5) if (i + j) % 2 == 0)
    if shape == 'x':
        return min(_box(x, y, cx, cy, .4, .055, a) for cx, cy in ((0, 0), (.5, .5), (.5, -.5), (-.5, .5), (-.5, -.5)) for a in (PI / 4, -PI / 4))
    if shape == 'spiral':
        return min(_seg(x, y, *s) for s in _SPIRAL) - .05
    if shape == 'lane':
        return _box(x, y, .515, 0, .515, .1)
    if shape == 'halfmoon':
        return max(math.hypot(x, y) - .56, -x)
    if shape == 'meteors':
        return min(math.hypot(x - a, y - b) for a, b in _METEORS) - .125
    raise ValueError(shape)


def opacity(d, px):
    """d = distance in yd at MODEL_SIZE, px = yd per pixel (soft edge)."""
    if d >= px / 2:
        return 0.0
    cover = min(1.0, .5 - d / px)
    edge = min(1.0, max(0.0, (d + EDGE_YD) / px + .5))
    glow = .30 * math.exp(min(0.0, d + EDGE_YD) / 0.5)   # a little brighter towards the edge
    return cover * max(FILL + glow * (1 - edge), EDGE * edge)


def _dxt5_alpha(vals):
    hi, lo = max(vals), min(vals)
    bits = 0
    if hi > lo:
        pal = [hi, lo] + [((7 - i) * hi + i * lo) // 7 for i in range(1, 7)]
        for i, v in enumerate(vals):
            bits |= min(range(8), key=lambda k: abs(pal[k] - v)) << (3 * i)
    return bytes((hi, lo)) + bits.to_bytes(6, 'little') + b'\xff\xff\xff\xff\0\0\0\0'   # colour: plain white


def make_blp(shape):
    x0, x1, yh, n = EXTENT[shape]
    mips, offs, w = [], [], n
    while True:
        px, py = (x1 - x0) / w, 2 * yh / w      # sizes per pixel (row = x, column = y, as the template's texture corners)
        soft = max(px, py) * MODEL_SIZE
        reach = math.hypot(px, py) * 2.9        # half a 4x4 block plus the soft pixel, in sizes
        out, cache = [], {}
        for br in range(0, w, 4):
            for bc in range(0, w, 4):
                d = distance(shape, x0 + (br + 2) * px, -yh + (bc + 2) * py)
                if d > reach:
                    vals = (0,) * 16
                elif d < -reach - (EDGE_YD + 3.0) / MODEL_SIZE:
                    vals = (int(FILL * 255 + .5),) * 16
                else:
                    vals = tuple(int(255 * opacity(MODEL_SIZE * distance(shape, x0 + (br + r + .5) * px, -yh + (bc + c + .5) * py), soft) + .5)
                                 if br + r < w and bc + c < w else 0 for r in range(4) for c in range(4))
                if vals not in cache:
                    cache[vals] = _dxt5_alpha(vals)
                out.append(cache[vals])
        mips.append(b''.join(out))
        if w == 1:
            break
        w //= 2
    pos, offsets, sizes = 148 + 1024, [0] * 16, [0] * 16
    for i, m in enumerate(mips):
        offsets[i], sizes[i] = pos, len(m)
        pos += len(m)
    # BLP2, type 1, DXT, 8-bit alpha, DXT5, mipmaps
    return struct.pack('<4sIBBBBII', b'BLP2', 1, 2, 8, 7, 1, n, n) + struct.pack('<16I16I', *offsets, *sizes) + bytes(1024) + b''.join(mips)


def make_model(tpl_m2, tpl_skin, shape, tint):
    """The template with our corners, bounds, tint, texture path and alpha blending; nothing else changes."""
    m, k = bytearray(tpl_m2), bytearray(tpl_skin)
    u32 = lambda b, o: struct.unpack_from('<I', b, o)[0]
    assert m[:4] == b'MD20' and u32(m, 4) == 272 and k[:4] == b'SKIN', 'unexpected template version'
    assert (u32(m, 60), u32(m, 72), u32(m, 80), u32(m, 112), u32(m, 88), u32(m, 28), u32(k, 28), u32(k, 36)) == (4, 1, 1, 1, 1, 3, 1, 1), 'unexpected template'
    x0, x1, yh, _ = EXTENT[shape]
    x0, x1, yh, z = x0 * MODEL_SIZE, x1 * MODEL_SIZE, yh * MODEL_SIZE, 0.2777778
    cx, rad = (x0 + x1) / 2, math.hypot(max(abs(x0), abs(x1)), yh)
    vo = u32(m, 64)
    for i, (x, y) in enumerate(((x0, -yh), (x1, -yh), (x0, yh), (x1, yh))):   # the template's corner order; its texture corners stay
        struct.pack_into('<3f', m, vo + 48 * i, x, y, z)
    box = (x0, -yh, z, x1, yh, z, rad)
    struct.pack_into('<7f', m, 160, *box)
    for i in range(3):
        struct.pack_into('<7f', m, u32(m, 32) + 64 * i + 32, *box)
    co = u32(m, 76)
    assert u32(m, co + 12) == 1, 'colour track'
    struct.pack_into('<3f', m, u32(m, u32(m, co + 16) + 4), *tint)
    wo = u32(m, 92)
    struct.pack_into('<h', m, u32(m, u32(m, wo + 16) + 4), 32767)              # texture weight: full (the texture has the opacity)
    mo = u32(m, 116)
    assert struct.unpack_from('<HH', m, mo) == (21, 4), 'material'
    struct.pack_into('<HH', m, mo, 21, 2)                                       # painted (alpha), not added light: shows on bright ground
    path = ('SPELLS\\ARPG\\Shape_%s.blp' % shape).encode() + b'\0'
    to = u32(m, 84)
    struct.pack_into('<II', m, to + 8, len(path), len(m))
    m += path + bytes(-(len(m) + len(path)) % 16)
    so = u32(k, 32)
    struct.pack_into('<7f', k, so + 20, cx, 0, z, cx, 0, z, math.hypot((x1 - x0) / 2, yh))
    return bytes(m), bytes(k)


def index_table():
    """[(shape, tint)] in Core::ShapeArtIndex / PoolArtIndex order."""
    return [(s, RED) for s in SHAPES] + [(s, ORANGE) for s in SHAPES] + [('circle', c) for c in POOLS]


def _db2_append(b, rows, texts=()):
    """Adds whole rows (uint32 lists); texts: {row number: {field: text}}."""
    hd = list(struct.unpack_from('<4s11I', b))
    n, f, rs, ss = hd[1:5]
    assert hd[0] == b'WDB2' and hd[9] == 0 and rs == f * 4 and len(b) == 48 + n * rs + ss, 'unexpected db2 layout'
    ids = {struct.unpack_from('<I', b, 48 + i * rs)[0] for i in range(n)}
    recs, strings = bytearray(b[48:48 + n * rs]), bytearray(b[48 + n * rs:])
    for i, row in enumerate(rows):
        row = list(row)
        assert row[0] not in ids and row[0] > max(ids) and len(row) == f, 'db2 row id'
        for field, text in dict(texts).get(i, {}).items():
            row[field] = len(strings)
            strings += text.encode() + b'\0'
        recs += struct.pack('<%dI' % f, *row)
    hd[1], hd[4] = n + len(rows), len(strings)
    return struct.pack('<4s11I', *hd) + bytes(recs) + bytes(strings)


def _storm(dll):
    s, P = ctypes.WinDLL(dll), ctypes.c_void_p
    s.SFileOpenArchive.argtypes = [ctypes.c_wchar_p, wintypes.DWORD, wintypes.DWORD, ctypes.POINTER(P)]
    s.SFileOpenPatchArchive.argtypes = [P, ctypes.c_wchar_p, ctypes.c_char_p, wintypes.DWORD]
    s.SFileOpenFileEx.argtypes = [P, ctypes.c_char_p, wintypes.DWORD, ctypes.POINTER(P)]
    s.SFileGetFileSize.argtypes = [P, P]
    s.SFileGetFileSize.restype = wintypes.DWORD
    s.SFileReadFile.argtypes = [P, P, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), P]
    s.SFileCloseFile.argtypes = s.SFileCloseArchive.argtypes = [P]
    return s


def _read(s, h, name):
    f = ctypes.c_void_p()
    if not s.SFileOpenFileEx(h, name.encode(), 0, ctypes.byref(f)):
        raise SystemExit('%s not found in the client' % name)
    n = s.SFileGetFileSize(f, None)
    buf, got = ctypes.create_string_buffer(n), wintypes.DWORD()
    s.SFileReadFile(f, buf, n, ctypes.byref(got), None)
    s.SFileCloseFile(f)
    return buf.raw[:got.value]


def client_sources(client_data, dll):
    """Template model + the three visual tables as the patched client sees them (read-only)."""
    s, out = _storm(dll), {}
    h = ctypes.c_void_p()
    if not s.SFileOpenArchive(os.path.join(client_data, 'model.MPQ'), 0, 0x100, ctypes.byref(h)):
        raise SystemExit('cannot open model.MPQ')
    out['m2'], out['skin'] = _read(s, h, TEMPLATE + '.M2'), _read(s, h, TEMPLATE + '00.skin')
    s.SFileCloseArchive(h)
    # The tables became .db2 in wow-update-base-17266; the later base updates patch them.
    build = lambda p: int(os.path.basename(p).split('-')[-1][:-4])
    ups = sorted((p for p in glob.glob(os.path.join(client_data, 'wow-update-base-*.MPQ')) if build(p) >= 17266), key=build)
    h = ctypes.c_void_p()
    if not ups or not s.SFileOpenArchive(ups[0], 0, 0x100, ctypes.byref(h)):
        raise SystemExit('cannot open wow-update-base-17266.MPQ')
    for p in ups[1:]:
        if not s.SFileOpenPatchArchive(h, p, b'', 0x100):
            raise SystemExit('cannot add %s' % p)
    for t in ('SpellVisualEffectName', 'SpellVisualKit', 'SpellVisual'):
        out[t] = _read(s, h, 'DBFilesClient\\%s.db2' % t)
    s.SFileCloseArchive(h)
    return out


def build(files, out_dir, client_data, dll):
    """Adds the models, textures and tables to files; returns the number of markers."""
    src, d = client_sources(client_data, dll), os.path.join(out_dir, 'shapes')
    os.makedirs(d, exist_ok=True)

    def put(inner, name, data):
        p = os.path.join(d, name)
        open(p, 'wb').write(data)
        files[inner.encode()] = p

    stamp = hashlib.sha1(open(os.path.abspath(__file__), 'rb').read()).hexdigest()[:10]
    for s in SHAPES:   # textures take a while: kept until this script changes
        p = os.path.join(d, 'Shape_%s.%s.blp' % (s, stamp))
        if not os.path.exists(p):
            open(p, 'wb').write(make_blp(s))
        files[('SPELLS\\ARPG\\Shape_%s.blp' % s).encode()] = p
    table = index_table()
    one, fl = 0x3F800000, lambda x: struct.unpack('<I', struct.pack('<f', x))[0]
    names, kits, visuals, texts = [], [], [], {}
    for i, (shape, tint) in enumerate(table):
        m2, skin = make_model(src['m2'], src['skin'], shape, tint)
        put('SPELLS\\ARPG\\Shape_%02d.M2' % i, 'Shape_%02d.M2' % i, m2)
        put('SPELLS\\ARPG\\Shape_%02d00.skin' % i, 'Shape_%02d00.skin' % i, skin)
        names.append([BASE + i, 0, one, one, fl(.01), fl(100), 0, one, 0])   # as the stock rows: name, area size, scale, min, max
        texts[i] = {1: 'Spells\\ARPG\\Shape_%02d.mdx' % i}
        kit = [BASE + i, 0xFFFFFFFF, 0xFFFFFFFF] + [0] * 36
        kit[15] = BASE + i                                                       # the art, as in the kits of Earthquake / Frost Trap
        kit[18:22] = [0xFFFFFFFF] * 4
        kits.append(kit)
        vis = [BASE + i] + [0] * 29
        vis[8], vis[10], vis[13], vis[18] = 34, 512, 0xFFFFFFFF, BASE + i       # 18 = the area trigger's kit
        visuals.append(vis)
    put('DBFilesClient\\SpellVisualEffectName.db2', 'SpellVisualEffectName.db2', _db2_append(src['SpellVisualEffectName'], names, texts))
    put('DBFilesClient\\SpellVisualKit.db2', 'SpellVisualKit.db2', _db2_append(src['SpellVisualKit'], kits))
    put('DBFilesClient\\SpellVisual.db2', 'SpellVisual.db2', _db2_append(src['SpellVisual'], visuals))
    return len(table)


def spell_rows(template):
    """Client Spell / SpellMisc / SpellEffect rows for the markers, from an existing custom spell (lob_spells.json)."""
    out = {'spell': [], 'misc': [], 'effect': []}
    for i in range(len(index_table())):
        sid = SPELL_BASE + i
        s, m, e = dict(template['spell'][0]), dict(template['misc'][0]), dict(template['effect'][0])
        old = s['row'][0]
        s['row'] = [sid if v == old else v for v in s['row']]
        s.update(name='Ground marker', desc='', tooltip='')
        m['row'] = [sid if v == old else v for v in m['row']]
        m['row'][20], m['row'][21], m['row'][22] = 0, BASE + i, 0
        e['row'] = [sid if v == old else v for v in e['row']]
        e['row'][0] = sid * 10
        out['spell'].append(s)
        out['misc'].append(m)
        out['effect'].append(e)
    return out


def write_samples():
    n = 81
    L = ['// Generated by arpg/client-patch/ground_shapes.py --samples: where the client art is painted (row = x forward, column = y left,',
         '// -2..2 sizes). Do not edit.', 'static int const GroundSampleGrid = %d;' % n,
         'struct GroundSample { char const* name; char const* rows[%d]; };' % n, 'static GroundSample const GroundSamples[] = {']
    g = [i / (n - 1) * 4 - 2 for i in range(n)]
    for s in SHAPES:
        L.append('    { "%s", {' % s)
        L += ['        "%s",' % ''.join('#' if distance(s, x, y) < 0 else '.' for y in g) for x in g]
        L.append('    } },')
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'unittests', 'ground_shape_samples.inc')
    open(p, 'w', newline='\n').write('\n'.join(L + ['};', '']))
    print('wrote', os.path.normpath(p))


if __name__ == '__main__' and '--samples' in sys.argv:
    write_samples()
