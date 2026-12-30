# join.py OLD_DIR NEW_DIR CHOICE.tsv OUT_DIR   a folder of people (cast.bin and p*.jpg) with each person's bytes from the old or the new one: column "choice" of CHOICE.tsv says new or old, everybody not in it stays old (needs numpy, PIL)
# Old people: byte for byte, and every picture they use keeps its number and its bytes. New people: only the number of the picture (layer) in their corners changes. A picture of the new folder that is the same as an old one under their triangles becomes that one;
# the others take the places of pictures nobody uses any more, then new places at the end. The motion comes from the old file and must be the same in the new one.
import csv, os, shutil, struct, sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
import castfile as c
SAME, EDGE, S = 3, 3, 1024      # how much a texel may differ (of 255) and still be the same picture; how far round the triangles is looked (odd, texels); the pictures' side
old, new, choice, out = sys.argv[1:5]; pick = {int(r['person']) for r in csv.DictReader(open(choice), delimiter='\t', quoting=3) if r['choice'] == 'new'}
(h, p, t), (g, q, u) = c.parts(old + '/cast.bin'), c.parts(new + '/cast.bin')
if h[:8] + h[12:16 + c.BONES * 12] != g[:8] + g[12:16 + c.BONES * 12] or c.clips(h) != c.clips(g) or t != u or [c.name(x) for x in p] != [c.name(x) for x in q]: sys.exit('the two casts differ in motion or people')
def used(x): return {int(l) for uv, lay, ix in c.meshes(np, x) for l in np.unique(lay)}
def data(d, l, s): f = f'{d}/p{l}_{s}.jpg'; return open(f, 'rb').read() if os.path.exists(f) else None
def pixels(d, l, s): f = f'{d}/p{l}_{s}.jpg'; return np.asarray(Image.open(f).convert('RGB' if s == 'c' else 'L')).astype(int).reshape(S, S, -1) if os.path.exists(f) else None
OLDS = {}
def olds(l, s): 
    if (l, s) not in OLDS: OLDS[l, s] = pixels(old, l, s)
    return OLDS[l, s]
want = {}      # new layer -> where the new people's triangles lie on it
for k in pick:
    for uv, lay, ix in c.meshes(np, q[k]):
        for l in used(q[k]):
            d = ImageDraw.Draw(want.setdefault(l, Image.new('L', (S, S))))
            for f in uv[ix[lay[ix[:, 0]] == l]] * S: d.polygon([tuple(x) for x in f], fill=255, outline=255)
n_old = c.layers(h); keep = {l for k in range(len(p)) if k not in pick for l in used(p[k])}; bytes_old = {(data(old, l, 'c'), data(old, l, 'a')): l for l in range(n_old)}; to, own = {}, []
for l in sorted(want):
    same = bytes_old.get((data(new, l, 'c'), data(new, l, 'a')))
    if same is None:      # (a picture may only have moved to another number)
        m = np.asarray(want[l].filter(ImageFilter.MaxFilter(EDGE))) > 0; N = [pixels(new, l, s) for s in 'ca']
        for o in range(n_old):
            P = [olds(o, s) for s in 'ca']
            if all((a is None) == (b is None) for a, b in zip(P, N)) and all(abs(a - b)[m].max() <= SAME for a, b in zip(P, N) if a is not None): same = o; break
    if same is None: own.append(l)
    else: to[l] = same
held = keep | set(to.values()); free = [l for l in range(n_old) if l not in held]; n = n_old
for l in own:
    if free: to[l] = free.pop(0)
    else: to[l] = n; n += 1
def renumber(x):
    b, at = bytearray(x), c.PERSON
    for _ in range(c.LODS):
        nv, ni = struct.unpack_from('<II', x, at); f = at + 32 + nv * (10 + 1 + 3 + 1 + 3); lay = np.cumsum(np.frombuffer(x, np.uint8, nv, f), dtype=np.uint8); r = np.array([to[int(l)] for l in lay], np.uint8); b[f:f + nv] = np.diff(r, prepend=np.uint8(0)).astype(np.uint8).tobytes(); at += 32 + nv * c.VERTEX + ni * 2
    return bytes(b)
os.makedirs(out, exist_ok=True); [os.remove(f'{out}/{f}') for f in os.listdir(out)]
mix = [renumber(q[k]) if k in pick else p[k] for k in range(len(p))]; c.write(out + '/cast.bin', h[:8] + struct.pack('<I', n) + h[12:], mix, t)
source = {to[l]: (new, l) for l in own}
for l in range(n):
    d, k = source.get(l, (old, l))
    for s in 'ca':
        if os.path.exists(f'{d}/p{k}_{s}.jpg'): shutil.copyfile(f'{d}/p{k}_{s}.jpg', f'{out}/p{l}_{s}.jpg')
# read back
m = c.parts(out + '/cast.bin')[1]; bad = [k for k in range(len(p)) if k not in pick and (m[k] != p[k] or any(data(out, l, s) != data(old, l, s) for l in used(p[k]) for s in 'ca'))]
for k in pick:
    for (uv, lay, ix), (uw, law, iy) in zip(c.meshes(np, q[k]), c.meshes(np, m[k])):
        if not ((uv == uw).all() and (ix == iy).all() and all(to[int(a)] == int(b) for a, b in zip(lay, law))): bad.append(k)
print(f'{len(pick)} new, {len(p) - len(pick)} old; layers {n_old} > {n}; new people\'s pictures: taken over {({a: b for a, b in to.items() if a not in own})}, their own {({l: to[l] for l in own})}; unused layers {[l for l in range(n) if l not in keep and l not in to.values()]}; wrong after reading back: {bad}')
