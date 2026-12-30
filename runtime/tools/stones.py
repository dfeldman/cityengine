#!/usr/bin/env python3
"""tools/stones.py: stones made in code -> ../public/props/prop-riprap-1..5.glb (broken granite blocks) and prop-chertbed-1..3.glb (thin tilted beds), LOD0..2, flat faces, two small pictures; adds them to index.json.
Run it again after build/live/props/pack.py, which writes index.json anew. Needs PIL only."""
import json, math, os, random, struct
from PIL import Image, ImageFilter
O = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'public', 'props')
dot = lambda a, b: a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
sub = lambda a, b: (a[0]-b[0], a[1]-b[1], a[2]-b[2])
cross = lambda a, b: (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def unit(a): l = math.sqrt(dot(a, a)) or 1; return (a[0]/l, a[1]/l, a[2]/l)
def clip(faces, n, d):  # a convex body cut by the plane n.p <= d
    out = []; rim = []
    for f in faces:
        g = []
        for i, a in enumerate(f):
            b = f[(i+1) % len(f)]; u, v = dot(n, a)-d, dot(n, b)-d
            if u <= 0: g.append(a)
            if (u < 0 < v) or (v < 0 < u): t = u/(u-v); p = tuple(a[k]+t*(b[k]-a[k]) for k in range(3)); g.append(p); rim.append(p)
        if len(g) > 2: out.append(g)
    if len(rim) > 2:
        c = tuple(sum(p[k] for p in rim)/len(rim) for k in range(3)); e = unit(cross(n, (0, 1, 0) if abs(n[1]) < .9 else (1, 0, 0))); w = cross(n, e); q = []
        for p in sorted(rim, key=lambda p: math.atan2(dot(sub(p, c), w), dot(sub(p, c), e))):
            if not q or math.dist(p, q[-1]) > 1e-4: q.append(p)
        if len(q) > 2 and math.dist(q[0], q[-1]) < 1e-4: q.pop()
        if len(q) > 2: out.append(q)
    return out
def box(x, y, z): v = lambda a, b, c: (a*x, b*y, c*z); return [[v(1,-1,-1),v(1,1,-1),v(1,1,1),v(1,-1,1)],[v(-1,-1,-1),v(-1,-1,1),v(-1,1,1),v(-1,1,-1)],[v(-1,1,-1),v(-1,1,1),v(1,1,1),v(1,1,-1)],[v(-1,-1,-1),v(1,-1,-1),v(1,-1,1),v(-1,-1,1)],[v(-1,-1,1),v(1,-1,1),v(1,1,1),v(-1,1,1)],[v(-1,-1,-1),v(-1,1,-1),v(1,1,-1),v(1,-1,-1)]]
def tris(faces): return sum(len(f)-2 for f in faces)
def broken(seed):  # a quarry block: a skewed box, big broken faces, then chipped edges and corners; the levels are the same cuts, fewer of them
    r = random.Random(seed); s = (.5, r.uniform(.30, .40), r.uniform(.34, .46)); F = box(*s); L = {}
    def cut(lo, hi, axes):
        nonlocal F
        n = unit(tuple(r.choice((-1, 1))*r.uniform(*axes[k])/s[k] for k in r.sample(range(3), 3) for k in (k,)) if 0 else tuple(r.choice((-1, 1))*r.uniform(*axes)/s[k] for k in range(3)))
        far = max(dot(n, p) for f in F for p in f); G = clip(F, n, far*r.uniform(lo, hi)); F = G
    for _ in range(4): cut(.70, .84, (.05, 1))
    L[2] = [list(f) for f in F]
    while tris(F) < 60: cut(.86, .94, (0, 1))
    L[1] = [list(f) for f in F]
    while tris(F) < 104: cut(.93, .975, (0, 1))
    L[0] = F
    return [[(f, .92+.16*random.Random(seed*99+i).random()) for i, f in enumerate(L[k])] for k in range(3)]
def beds(seed):  # chert: hard red beds a hand thick with dark shale between, tilted together, each broken off at its own length
    r = random.Random(seed); n = 8; tilt = math.radians(r.uniform(32, 50)); out = []
    for lod in range(3):
        r.seed(seed); F = []; y = -.5; every = (1, 1, 3)[lod]
        for i in range(n):
            t = r.uniform(.075, .135); a, b, c, d = -.85+r.uniform(0, .5), .85-r.uniform(0, .5), -.55+r.uniform(0, .3), .55-r.uniform(0, .3); j = [r.uniform(-.1, .1) for _ in range(4)]; tone = r.uniform(.78, 1.12)
            if i % every == 0:
                h = t*(1 if every == 1 else 2.7); w = .05*math.sin(i*1.3+seed); top, bot = [], []
                ring = [(a+j[0], c), (b+j[1], c+j[2]), (b, d+j[3]), (a, d)] if lod == 2 else [(a+j[0], c), ((a+b)/2, c-.07+j[1]), (b+j[1], c+j[2]), (b, d+j[3]), ((a+b)/2+j[2], d+.06), (a, d)]
                for p in ring: bot.append((p[0], y+w*p[0], p[1])); top.append((p[0]*.97, y+h*.86+w*p[0], p[1]*.96))
                F.append((top[::-1], tone)); m = len(ring)
                for q in range(m): F.append(([bot[q], top[q], top[(q+1) % m], bot[(q+1) % m]], tone*.9))
            y += t
        co, si = math.cos(tilt), math.sin(tilt); G = []
        for f, tone in F:
            g = [(p[0], p[1]*co-p[2]*si, p[1]*si+p[2]*co) for p in f]; n_ = cross(sub(g[1], g[0]), sub(g[2], g[0])); mid = tuple(sum(p[k] for p in g)/len(g) for k in range(3)); G.append((g, tone))
        out.append(G)
    return out
def glb(name, levels, pic, uvm, outward):
    lo = [min(p[k] for f, _ in levels[0] for p in f) for k in range(3)]; hi = [max(p[k] for f, _ in levels[0] for p in f) for k in range(3)]; cx, cz = (lo[0]+hi[0])/2, (lo[2]+hi[2])/2
    B = bytearray(); V = []; A = []; M = []; cnt = []
    def acc(rows, ty, ct, fmt):
        while len(B) % 4: B.append(0)
        o = len(B); [B.extend(struct.pack(fmt, *q)) for q in rows]; V.append({'buffer': 0, 'byteOffset': o, 'byteLength': len(B)-o}); a = {'bufferView': len(V)-1, 'componentType': ct, 'count': len(rows), 'type': ty}
        if ty == 'VEC3' and not any('min' in x and x.get('_k') == len(M) for x in A): a.update(min=[min(q[k] for q in rows) for k in range(3)], max=[max(q[k] for q in rows) for k in range(3)])
        A.append(a); return len(A)-1
    for k, lev in enumerate(levels):
        P, N, U, C, I = [], [], [], [], []
        for f, tone in lev:
            g = [(p[0]-cx, p[1]-lo[1], p[2]-cz) for p in f]; n = unit(cross(sub(g[1], g[0]), sub(g[2], g[0])))
            for q in range(2, len(g)-1): 
                if n == (0, 0, 0): n = unit(cross(sub(g[q], g[0]), sub(g[q+1], g[0])))
            if outward:
                m = tuple(sum(p[q] for p in f)/len(f) for q in range(3))
                if dot(n, m) < 0: g = g[::-1]; n = tuple(-q for q in n)
            e = unit(cross((0, 1, 0), n)) if abs(n[1]) < .9 else (1, 0, 0); w = cross(n, e); b = len(P)
            for p in g: P.append(p); N.append(n); U.append((dot(p, e)*uvm+tone*7, -dot(p, w)*uvm+tone*3)); C.append(tuple([min(1, tone*(.72+.28*min(1, p[1]/.35)))]*3))
            for q in range(1, len(g)-1): I += [(b,), (b+q,), (b+q+1,)]
        at = {'POSITION': acc(P, 'VEC3', 5126, '<3f'), 'NORMAL': acc(N, 'VEC3', 5126, '<3f'), 'TEXCOORD_0': acc(U, 'VEC2', 5126, '<2f'), 'COLOR_0': acc(C, 'VEC3', 5126, '<3f')}; M.append({'name': f'LOD{k}', 'primitives': [{'attributes': at, 'indices': acc(I, 'SCALAR', 5123, '<H'), 'material': 0}]}); cnt.append(len(I)//3)
    while len(B) % 4: B.append(0)
    j = {'asset': {'version': '2.0', 'generator': 'runtime/tools/stones.py'}, 'scene': 0, 'scenes': [{'nodes': [0, 1, 2]}], 'nodes': [{'mesh': k, 'name': f'LOD{k}'} for k in range(3)], 'meshes': M, 'materials': [{'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicFactor': 0, 'roughnessFactor': .9}}], 'textures': [{'source': 0}], 'images': [{'uri': pic}], 'accessors': A, 'bufferViews': V, 'buffers': [{'byteLength': len(B)}]}
    t = json.dumps(j, separators=(',', ':')).encode(); t += b' '*(-len(t) % 4); open(f'{O}/{name}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28+len(t)+len(B))+struct.pack('<I4s', len(t), b'JSON')+t+struct.pack('<I4s', len(B), b'BIN\0')+B)
    print(name, 'triangles', cnt, 'size', [round(hi[k]-lo[k], 2) for k in range(3)])
    return {'file': name+'.glb', 'top': round(hi[1]-lo[1], 3), 'radius': round(max(math.hypot(p[0]-cx, p[2]-cz) for f, _ in levels[0] for p in f), 3)}
def noise(w, cells, seed):  # tiling grey noise
    r = random.Random(seed); im = Image.new('L', (cells, cells)); im.putdata([r.randrange(256) for _ in range(cells*cells)]); t = Image.new('L', (cells*3, cells*3)); [t.paste(im, (a*cells, b*cells)) for a in range(3) for b in range(3)]
    return list(t.resize((w*3, w*3), Image.BICUBIC).crop((w, w, 2*w, 2*w)).getdata())
def picture(name, base, warm, layers, spots, bands=0):
    W = 256; L = [(noise(W, c, 7+c), a) for c, a in layers]; r = random.Random(5); px = []
    for i in range(W*W):
        v = 1+sum((n[i]/255-.5)*a for n, a in L); h = (L[0][0][i]/255-.5)*warm
        if bands: v *= 1-.22*max(0, math.sin((i//W)/W*2*math.pi*bands+(L[1][0][i]/255)*2.5))
        s = r.random(); v *= .62 if s < spots else 1.16 if s < spots*2 else 1
        px.append(tuple(max(0, min(255, int(base[k]*v*(1+h*(1, 0, -1)[k])))) for k in range(3)))
    im = Image.new('RGB', (W, W)); im.putdata(px); im.filter(ImageFilter.GaussianBlur(.5)).save(f'{O}/{name}', quality=86)
picture('riprap.jpg', (134, 131, 125), .10, ((5, .22), (17, .22), (60, .22)), .07)
picture('chertbed.jpg', (112, 76, 63), .10, ((4, .30), (13, .28), (50, .26)), .02, 5)
new = []
for i in range(5): new.append({**glb(f'prop-riprap-{i+1}', broken(31+i*7), 'riprap.jpg', .9, True), 'kind': 'riprap', 'city': 'both', 'open': False})
for i in range(3): new.append({**glb(f'prop-chertbed-{i+1}', beds(11+i), 'chertbed.jpg', 1.1, False), 'kind': 'bed', 'city': 'sf', 'open': False})
p = O+'/index.json'; J = json.load(open(p)); names = {q['file'] for q in new}; J['props'] = [q for q in J['props'] if q['file'] not in names]+new; json.dump(J, open(p, 'w'), indent=0); print(len(J['props']), 'props')
