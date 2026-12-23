# cars_unpack.py passenger.glb civil.glb outdir: takes the vehicles we use out of comrade1280's two packs (CC BY 4.0), lettering left behind, into the street's axes.
# Run with python3 -I. Then tools/bake_cars.cpp makes the levels of detail and the skins.
import sys, json, struct, math, array
CARS = [('P', 'Compact Body', 1.0), ('P', 'Coupe Body', .95), ('P', 'Hatchback Body', .95), ('P', 'minivan body', .92), ('P', 'Offroad Body', .92), ('P', 'Pickup Body', .92), ('P', 'Sedan Body', .94), ('P', 'Sport body', .95), ('P', 'SUV Body', .92), ('P', 'Wagon Body', .94),
        ('C', 'ambulance', .97), ('C', 'citybus', 1.0), ('C', 'fire_truck', .95), ('C', 'garbage_truck', .97), ('C', 'police_sedan', .95), ('C', 'rdservtruck', .97), ('C', 'school_bus', .97), ('C', 'taxi', .95), ('C', 'towtruck', .97), ('C', 'postvan', .97)]
def load(f):
    b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; return json.loads(b[20:20 + n]), b[28 + n:]
def mul(a, b): return [sum(a[k * 4 + r] * b[c * 4 + k] for k in range(4)) for c in range(4) for r in range(4)]
def local(q):
    if 'matrix' in q: return q['matrix']
    t, r, s = q.get('translation', [0, 0, 0]), q.get('rotation', [0, 0, 0, 1]), q.get('scale', [1, 1, 1]); x, y, z, w = r
    return [(1-2*(y*y+z*z))*s[0], 2*(x*y+z*w)*s[0], 2*(x*z-y*w)*s[0], 0, 2*(x*y-z*w)*s[1], (1-2*(x*x+z*z))*s[1], 2*(y*z+x*w)*s[1], 0, 2*(x*z+y*w)*s[2], 2*(y*z-x*w)*s[2], (1-2*(x*x+y*y))*s[2], 0, *t, 1]
def inv(m):                                        # affine
    a, b, c, d, e, f, g, h, i = m[0], m[4], m[8], m[1], m[5], m[9], m[2], m[6], m[10]; D = a*(e*i-f*h) - b*(d*i-f*g) + c*(d*h-e*g)
    R = [(e*i-f*h)/D, (f*g-d*i)/D, (d*h-e*g)/D, (c*h-b*i)/D, (a*i-c*g)/D, (b*g-a*h)/D, (b*f-c*e)/D, (c*d-a*f)/D, (a*e-b*d)/D]; t = m[12:15]
    return [R[0], R[1], R[2], 0, R[3], R[4], R[5], 0, R[6], R[7], R[8], 0, *[-(R[k]*t[0] + R[k+3]*t[1] + R[k+6]*t[2]) for k in range(3)], 1]
def acc(j, B, i):
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; t = {5126: 'f', 5125: 'I', 5123: 'H', 5121: 'B'}[a['componentType']]; z = struct.calcsize(t)
    st = v.get('byteStride', n * z); o = v.get('byteOffset', 0) + a.get('byteOffset', 0); return [struct.unpack_from('<%d%s' % (n, t), B, o + k * st) for k in range(a['count'])]
P, C = load(sys.argv[1]), load(sys.argv[2]); out = sys.argv[3]
for ci, (pack, name, scale) in enumerate(CARS):
    j, B = P if pack == 'P' else C; N = j['nodes']; W = {}
    def walk(i, m):
        W[i] = mul(m, local(N[i])); [walk(c, W[i]) for c in N[i].get('children', [])]
    for r in j['scenes'][0]['nodes']: walk(r, [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1])
    body = next(i for i, q in enumerate(N) if q.get('name') == name); I = inv(W[body]); parts = [(body, 0)]
    if pack == 'P':                                      # its wheels: the four nearest wheel nodes
        d = lambda i: math.dist(W[i][12:15], W[body][12:15]); parts += [(i, 1) for i in sorted((i for i, q in enumerate(N) if q.get('name', '').startswith('Wheel') and 'mesh' not in q), key=d)[:4]]
    tris = []; tex = {}
    for top, wheel in parts:
        stack = [top]
        while stack:
            i = stack.pop(); stack += N[i].get('children', []); q = N[i]
            if 'mesh' not in q: continue
            for p in j['meshes'][q['mesh']]['primitives']:
                mt = j['materials'][p['material']]; nm = mt['name'].lower()
                if 'decal' in nm: continue
                kind = 2 if 'glass' in nm else 3 if 'optic' in nm else 1 if wheel and 'whee' in nm else 0; b = mt.get('pbrMetallicRoughness', {})
                if kind != 2 and kind not in tex: tex[kind] = (b['baseColorTexture']['index'], b.get('metallicRoughnessTexture', {}).get('index', -1))
                A = p['attributes']; M = mul(I, W[i]); pos, nor, uv, ix = acc(j, B, A['POSITION']), acc(j, B, A['NORMAL']), acc(j, B, A['TEXCOORD_0']) if 'TEXCOORD_0' in A else None, acc(j, B, p['indices']); V = []
                for k, v in enumerate(pos):
                    g = [M[r] * v[0] + M[4 + r] * v[1] + M[8 + r] * v[2] + M[12 + r] for r in range(3)]; h = nor[k]; h = [M[r] * h[0] + M[4 + r] * h[1] + M[8 + r] * h[2] for r in range(3)]; l = math.hypot(*h) or 1; s = .001 * scale
                    V.append((-g[0] * s, g[2] * s, -g[1] * s, -h[0] / l, h[2] / l, -h[1] / l, *(uv[k] if uv else (0, 0))))
                for t in range(0, len(ix), 3): tris.append((kind + 16 * (wheel and parts.index((top, wheel))), [V[ix[t + e][0]] for e in (0, 2, 1)]))
    lo = min(v[1] for _, t in tris for v in t); f = open('%s/car%d.raw' % (out, ci), 'wb'); f.write(struct.pack('<I', len(tris)))
    for k, t in tris: f.write(struct.pack('<I24f', k, *[x - (lo if e == 1 else 0) for v in t for e, x in enumerate(v)]))
    us = [v[6 + e] for k, t in tris if k & 15 != 2 for v in t for e in (0, 1)]; bb = [(round(min(v[e] for _, t in tris for v in t), 2), round(max(v[e] for _, t in tris for v in t), 2)) for e in range(3)]
    for kind, ts in tex.items():
        for s, t in zip('cr', ts):
            if t < 0: continue
            v = j['bufferViews'][j['images'][j['textures'][t]['source']]['bufferView']]; o = v.get('byteOffset', 0); open('%s/car%d_%d%s.img' % (out, ci, kind, s), 'wb').write(B[o:o + v['byteLength']])
    print(name, len(tris), 'tris', bb, 'uv %.2f %.2f' % (min(us), max(us)), tex)
