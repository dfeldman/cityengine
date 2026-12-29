# tone.py -- render.py's rooms (npz) -> 8 bit pictures for pack.py: <id>_0.png (the shell: rgb, alpha = the daylight's share), _1.png, _2.png (what stands free, the window: rgb, alpha = where it is),
# _d.png (depth of each layer in r, g, b; the daylight's share of layer 1 in a). Runs in Blender's own Python, for its numpy and OpenImageIO (make.sh)
import sys, os, glob, numpy as np
import OpenImageIO as oiio
opt = {'in': '/tmp/rooms', 'city': 'french,american'}
for a in sys.argv[1:]: k, _, v = a.lstrip('-').partition('='); opt[k] = v or '1'
LAMP, DAY = .30, .13      # the shell's mean light from its lamps and from the window, as stored
KNEE, TOP = .55, 1.0      # above the knee the lights roll off
AUX_W = 320               # the depth picture's width
GROW = 14                 # how far (px) colour and depth run on past a layer's edge
def srgb(x): x = np.clip(x, 0, 1); return np.where(x < .0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - .055)
def grow(v, a, n):   # fill where a is low from the neighbours
    v, k = v.copy(), a > .5; v[~k] = 0
    for _ in range(n):
        if k.all(): break
        s, w = np.zeros_like(v), np.zeros(k.shape)
        for ax, d in ((0, 1), (0, -1), (1, 1), (1, -1)): q = np.roll(k, d, ax); s += np.roll(v, d, ax) * (q[..., None] if v.ndim > 2 else q); w += q
        f = ~k & (w > 0); v[f] = s[f] / (w[f][..., None] if v.ndim > 2 else w[f]); k = k | f
    return v, k
def down(x, w, h): H, W = x.shape; return x[:H // h * h, :W // w * w].reshape(h, H // h, w, W // w).mean((1, 3))   # box mean (W and H are whole multiples)
def pick(x, w, h): H, W = x.shape; return x[((np.arange(h) + .5) * H / h).astype(int)][:, ((np.arange(w) + .5) * W / w).astype(int)]
def save(p, x): b = oiio.ImageBuf(oiio.ImageSpec(x.shape[1], x.shape[0], x.shape[2], oiio.UINT8)); b.set_pixels(oiio.ROI(), np.ascontiguousarray((np.clip(x, 0, 1) * 255 + .5).astype(np.uint8))); b.specmod().attribute('oiio:UnassociatedAlpha', 1); b.write(p)
for city in opt['city'].split(','):
    for f in sorted(glob.glob(f"{opt['in']}/{city}/*.npz")):
        o = f[:-4]
        if os.path.exists(o + '_d.png') and os.path.getmtime(o + '_d.png') > os.path.getmtime(f) and 'force' not in opt: continue
        r = np.load(f); d, l = r['mean']; a, b = LAMP / max(l, 1e-4), DAY / max(d, 1e-4); H, W = r['z0'].shape; h = round(AUX_W * H / W / 4) * 4; Z = []; S = []
        for i in range(3):
            c, z, s = r[f'c{i}'].astype(float), r[f'z{i}'].astype(float), r[f's{i}'].astype(float); g = a * (1 - s) + b * s; s = b * s / np.maximum(g, 1e-6); rgb = np.maximum(c[..., :3], 0) * g[..., None]; m = rgb.max(-1); q = np.where(m > KNEE, KNEE + (TOP - KNEE) * (1 - np.exp(-(m - KNEE) / (TOP - KNEE))), m); rgb = rgb * (q / np.maximum(m, 1e-6))[..., None]
            if i: al = c[..., 3]; rgb, _ = grow(rgb, al, GROW); z, k = grow(z, al, GROW); z[~k] = 1; s, _ = grow(s, al, GROW)
            else: al = s
            save(f'{o}_{i}.png', np.concatenate([srgb(rgb), al[..., None]], -1)); Z.append(pick(z, AUX_W, h)); S.append(down(s, AUX_W, h))
        save(o + '_d.png', np.stack([*Z, S[1]], -1)); print('TONED', city, os.path.basename(o), flush=True)
