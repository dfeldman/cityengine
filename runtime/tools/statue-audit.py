#!/usr/bin/env python3
"""statue-audit.py CITY-REGION printed.tsv [printed.tsv.hosts] — every placed statue checked by numbers: files, textures, size against the entry, doubles, footing.
The tsv comes from a game started with GP_STATUE_PRINT=file (statues_port.cpp). Read-only; prints a line for each doubt."""
import json, math, os, struct, sys, collections
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); KIT = os.environ.get('KIT', '/Users/dfeldman/assetkit'); region = sys.argv[1]
W = P + '/../public/landmarks/'; name = {'paris': 'paris', 'sf': 'san-francisco'}[region]
rows = json.load(open(W + name + '-statues.json'))
if os.path.exists(W + name + '-statues-img2glb.json'): rows += json.load(open(W + name + '-statues-img2glb.json'))
idx = {}
for r in ('sf', 'paris'): idx.update(json.load(open(f'{P}/assets/statue-models-{r}.json'))['models'])
def mats(n): return [[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]
def nodeM(n):
    if 'matrix' in n: m = n['matrix']; return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    t, q, s = n.get('translation', [0,0,0]), n.get('rotation', [0,0,0,1]), n.get('scale', [1,1,1]); x, y, z, w = q
    R = [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]
    return [[R[i][j] * s[j] for j in range(3)] + [t[i]] for i in range(3)] + [[0,0,0,1]]
def mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]
def glb(path):
    """bounds, triangles, picture formats, base textures missing"""
    f = open(path, 'rb'); f.seek(12); n, _ = struct.unpack('<II', f.read(8)); g = json.loads(f.read(n)); lo, hi = [1e9] * 3, [-1e9] * 3; tri = 0; bare = 0; col = 0
    def walk(i, M):
        nonlocal tri, bare, col
        nd = g['nodes'][i]; M = mul(M, nodeM(nd))
        if 'mesh' in nd:
            for p in g['meshes'][nd['mesh']]['primitives']:
                a = g['accessors'][p['attributes']['POSITION']]; tri += g['accessors'][p['indices']]['count'] // 3 if 'indices' in p else a['count'] // 3; col += 'COLOR_0' in p['attributes']
                mt = g.get('materials', [])[p['material']] if 'material' in p else {}; bare += 'baseColorTexture' not in mt.get('pbrMetallicRoughness', {})
                for k in range(8):
                    c = [a['max' if k >> j & 1 else 'min'][j] for j in range(3)]
                    for r in range(3): v = sum(M[r][j] * c[j] for j in range(3)) + M[r][3]; lo[r] = min(lo[r], v); hi[r] = max(hi[r], v)
        for c in nd.get('children', []): walk(c, M)
    for i in g['scenes'][g.get('scene', 0)]['nodes']: walk(i, mats(0))
    return dict(lo=lo, hi=hi, tri=tri, bare=bare, col=col, pics=sorted({im.get('mimeType', '?') for im in g.get('images', [])}), ext=g.get('extensionsRequired', []))
at = {}
for l in open(sys.argv[2]):
    c = l.rstrip('\n').split('\t'); at[c[1]] = list(map(float, c[2:]))
hosts = {}
if len(sys.argv) > 3:
    for l in open(sys.argv[3]): c = l.rstrip('\n').split('\t'); hosts[c[1]] = (float(c[2]), float(c[3]), float(c[4]), c[5], float(c[6]))
out = collections.defaultdict(list); cache = {}; pos = []; ids = collections.Counter(e['id'] for e in rows)
for i, n in ids.items():
    if n > 1: out['same id twice'].append(i)
for e in rows:
    i = e['id']; a = e.get('asset'); info = idx.get(a) if a else None; own = 'lat' in e
    if not a and not e.get('model'): out['a pedestal without a model'].append(i); continue
    if a and not info: out['model not in the index'].append(f'{i} ({a})'); continue
    pat = info['path'] if info else 'models/' + e.get('model', ''); full = None
    if info and not pat: out['no file on disk'].append(f'{i} ({a})'); continue
    if info: full = f'{KIT}/{pat}'
    else:
        full = next((q for q in (f'{P}/../public/models/{e["model"]}', f'{KIT}/public/{e["model"]}', f'{KIT}/public/models/{e["model"]}') if os.path.exists(q)), None)
        if not full: out['no file on disk'].append(f'{i} (model {e["model"]})'); continue
    for L in range(info['lods'] if info else 1):
        q = full.replace('{lod}', str(L))
        if not os.path.exists(q): out['a level missing'].append(f'{i} lod{L}'); continue
        if q not in cache: cache[q] = glb(q)
    q = full.replace('{lod}', '0'); m = cache.get(q)
    if not m: continue
    if any('ktx' in p for p in m['pics']) and not e.get('shader'): out['KTX2 picture the game cannot read'].append(i)
    if m['bare'] and not m['col'] and not e.get('shader') and (not info or info['material'] == 'textured'): out['no picture and no finish'].append(f'{i} ({info["material"] if info else "-"})')
    s = [m['hi'][k] - m['lo'][k] for k in range(3)]; ax = 'xyz'.index(info['axis']) if info else 1; metres = e.get('height', info['metres'] if info else 3); sc = metres / max(.01, s[ax]); h, wide = s[1] * sc, max(s[0], s[2]) * sc
    if e.get('height') and info and abs(math.log(e['height'] / info['metres'])) > .35 and ax == 1: out['height far from the index'].append(f'{i}: entry {e["height"]}, index {info["metres"]}')
    if ax != 1 and e.get('height') : out['height given but the index measures along ' + info['axis']].append(f'{i}: {e["height"]} along {info["axis"]} -> {h:.1f} m high')
    if h > 14 or h < .35 or wide > 25: out['odd size'].append(f'{i}: {h:.1f} high, {wide:.1f} wide')
    if wide > 2.5 * h and h > .8 and not e.get('float'): out['very flat'].append(f'{i}: {h:.1f} high, {wide:.1f} wide')
    ped = e.get('plinth') or (info.get('plinth', {}).get('size') if info and info.get('plinth', {}).get('state') == 'needed' and not e.get('raise') else None); pil = e.get('pylon') or []
    top = pil[-1].get('top', pil[-1].get('base')) if pil else None; foot = ped[:2] if ped else top
    if foot and not e.get('front') and foot:
        fx, fz = (s[0], s[2]) if info and info['front'] in ('+z', '-z') else (s[2], s[0]); fx *= sc; fz *= sc
        if fx > foot[0] * 1.6 and fz > foot[1] * 1.6: out['much bigger than its pedestal'].append(f'{i}: {fx:.1f} x {fz:.1f} on {foot[0]} x {foot[1]}')
        elif fx * 3 < foot[0] and fz * 3 < foot[1]: out['pedestal far too big'].append(f'{i}: {fx:.1f} x {fz:.1f} on {foot[0]} x {foot[1]}')
    if i in at:
        x, z, y, g, t, lo, hi, sea = at[i]; pos.append((x, z, y, h, i, a))
        tag = (' [y given]' if 'y' in e else '') + (' [raise]' if 'raise' in e else '')
        if not e.get('float'):
            if g > hi + .3: out['foot above the ground'].append(f'{i}: {g - t:+.2f} m{tag}')
            elif g < lo - .3: out['foot below the ground'].append(f'{i}: {g - t:+.2f} m{tag}')
            if hi - lo > .8: out['on a slope (1 m round)'].append(f'{i}: {hi - lo:.1f} m; foot {g - lo:+.2f} over the lowest')
    elif i in hosts: x, z, y, hn, t = hosts[i]; pos.append((x, z, y, h, i, a))
    elif own: out['own place but not printed'].append(i)
    else: out['host never came'].append(f'{i} -> {e["attach"]["to"]}')
pos.sort()
for n, p in enumerate(pos):
    for q in pos[n + 1:]:
        if q[0] - p[0] > 2: break
        if math.hypot(q[0] - p[0], q[1] - p[1]) < 2 and p[2] < q[2] + q[3] and q[2] < p[2] + p[3]: out['two within 2 m'].append(f'{p[4]} | {q[4]}: {math.hypot(q[0]-p[0], q[1]-p[1]):.1f} m' + (' SAME MODEL' if p[5] == q[5] else ''))
print(len(rows), 'rows,', len(at), 'with their own place,', len(hosts), 'attached and seen')
for k, v in out.items(): print(f'\n## {k}: {len(v)}'); print('\n'.join('  ' + x for x in v[:int(os.environ.get("N", 60))]))
