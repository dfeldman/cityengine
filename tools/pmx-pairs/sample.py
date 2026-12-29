"""Pick street photos from Panoramax across the paris-centre box for a photo/game comparison.

  python3 -I tools/pmx-pairs/sample.py <outdir> [clusters=20] [per=5] [seed=1]

Clusters: random points in the box; at each, a ±CLUSTER_M search; keeps flat (non-360) pictures with an azimuth and
a field of view, spaced SPACING_M apart, newest first. Saves <outdir>/photo/<id>.jpg (cropped to the game shot's
aspect) and <outdir>/pairs.json: id, cluster, lat, lon, azimuth, vfov (vertical, degrees, after the crop), date.
"""
import json, math, os, random, sys, urllib.request
from PIL import Image

ORIGIN = (48.8605, 2.332)            # paris-centre v3 index origin
BOX = (-19000, 10300, -7900, 4175)   # x0 x1 z0 z1 metres (index.json box)
CLUSTER_M, SPACING_M = 110, 30
TILE = 200                            # v3 tiles; a cluster centre must be on a tile with buildings and streets
PITCH = {'imajbox 3TX+': 10}          # degrees the rig looks down (vanishing point ~35 % down the frame); others 0
ASPECT = 1.75                         # look-at res=low/med is 350x200 / 700x400
FOV_MIN, FOV_MAX = 45, 110
MIN_YEAR = 2019
OUT_W = 700

def ll(x, z):  # rough inverse of the city projection (+x east, +z north: src/city/geo.ts)
    lat = ORIGIN[0] + z / 110574.0
    lon = ORIGIN[1] + x / (111320.0 * math.cos(math.radians(ORIGIN[0])))
    return lat, lon

def search(la, lo, r):
    dla, dlo = r / 110574, r / (111320 * math.cos(math.radians(la)))
    u = f"https://api.panoramax.xyz/api/search?bbox={lo-dlo},{la-dla},{lo+dlo},{la+dla}&limit=300"
    try: return json.load(urllib.request.urlopen(u, timeout=40)).get('features', [])
    except Exception as e: print('search failed', e); return []

def main():
    out = sys.argv[1]; kw = dict(a.split('=') for a in sys.argv[2:])
    nc, per = int(kw.get('clusters', 20)), int(kw.get('per', 5)); random.seed(int(kw.get('seed', 1)))
    os.makedirs(f"{out}/photo", exist_ok=True)
    idx = json.load(open(os.path.join(os.path.dirname(__file__), '../../public/cities/paris-centre/v3/index.json')))
    good = {(t['tx'], t['ty']) for t in idx['tiles'] if t['buildings'] >= 8 and t['edges'] > 0}
    pairs, tries, c, used = [], 0, 0, set()
    while c < nc and tries < nc * 15:
        tries += 1
        x, z = random.uniform(BOX[0], BOX[1]), random.uniform(BOX[2], BOX[3])
        if (math.floor(x / TILE), math.floor(z / TILE)) not in good: continue
        la, lo = ll(x, z)
        fs = []
        for f in search(la, lo, CLUSTER_M):
            p = f['properties']; io = p.get('pers:interior_orientation') or {}; fov = io.get('field_of_view')
            if p.get('view:azimuth') is None or not fov or not (FOV_MIN <= fov <= FOV_MAX): continue
            if (p.get('datetime') or '0')[:4] < str(MIN_YEAR): continue
            dims = io.get('sensor_array_dimensions') or [4, 3]
            if f.get('collection') in used: continue
            fs.append((p.get('datetime'), f, fov, dims))
        random.shuffle(fs)  # not newest-first: that gave five frames of one sequence
        kept = []
        for dt, f, fov, dims in fs:
            fo, fa = f['geometry']['coordinates']
            if any(math.hypot((fo - k[1]) * 73000, (fa - k[0]) * 110574) < SPACING_M for k in kept): continue
            col = f.get('collection')
            if sum(k[2].get('collection') == col for k in kept) >= 1: continue  # one per sequence
            if any(abs((f['properties']['view:azimuth'] - k[2]['properties']['view:azimuth'] + 180) % 360 - 180) < 25 for k in kept): continue
            kept.append((fa, fo, f, fov, dims, dt))
            if len(kept) >= per: break
        if len(kept) < max(2, per - 2): continue
        used |= {k[2].get('collection') for k in kept}
        for fa, fo, f, fov, dims, dt in kept:
            pid = f['id']; a = f['assets']; h = (a.get('sd') or a.get('hd') or a.get('thumb'))['href']
            p = f"{out}/photo/{pid}.jpg"
            try: urllib.request.urlretrieve(h, p)
            except Exception as e: print('fetch failed', pid, e); continue
            im = Image.open(p).convert('RGB'); W, H = im.size
            if W < H: os.remove(p); continue  # portrait: skip
            # field_of_view is horizontal over the full width; crop to ASPECT keeping the centre
            t = math.tan(math.radians(fov / 2))
            if W / H > ASPECT:  # too wide: cut the sides
                w2 = H * ASPECT; im = im.crop((int((W - w2) / 2), 0, int((W + w2) / 2), H)); t *= w2 / W; W = w2
            else:  # too tall: cut top and bottom equally (keeps the horizon in the middle)
                h2 = W / ASPECT; im = im.crop((0, int((H - h2) / 2), W, int((H + h2) / 2))); H = h2
            vfov = math.degrees(2 * math.atan(t / ASPECT))
            im.resize((OUT_W, int(OUT_W / ASPECT))).save(p, quality=85)
            pairs.append(dict(id=pid, cluster=c, lat=fa, lon=fo, az=f['properties']['view:azimuth'], vfov=round(vfov, 1),
                              date=dt[:10], pitch=PITCH.get((f['properties'].get('pers:interior_orientation') or {}).get('camera_model'), 0), cam=(f['properties'].get('pers:interior_orientation') or {}).get('camera_model')))
        print('cluster', c, round(x), round(z), len(fs), 'kept', len(kept), flush=True); c += 1
        json.dump(pairs, open(f"{out}/pairs.json", 'w'), indent=1)
    print('pairs', len(pairs))

if __name__ == '__main__': main()
