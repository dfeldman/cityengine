#!/usr/bin/env python3
"""Build data packs (runtime/ASSETS.md).

  build-packs.py pack  --id paris-basic --kind basic --city paris-centre --name Paris \
                       --list files.txt [--requires shared] [--bbox lat0,lon0,lat1,lon1] [--out runtime/build/packs]
  build-packs.py index [--out runtime/build/packs] [--base-url https://.../packs/]
  build-packs.py verify PACK.zip          every entry byte-equal to the repo file it came from

The file list holds repo-relative paths, one per line. A `GP_FILE <rel> <from> <bytes>` line (the game's
GP_FILELOG output) or a bare path both work; '#' starts a comment. Paths that don't exist are reported and left out.
A pack never holds files of a pack it requires: pass --exclude <other pack's list> to drop them.
Packs repackage existing files as they are. Nothing is uploaded from here.
"""
import argparse, datetime, hashlib, json, os, subprocess, sys, zipfile

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
STORED = {'.png', '.jpg', '.jpeg', '.webp', '.glb', '.ktx', '.ktx2', '.astc', '.gz', '.zip', '.ogg', '.mp3'}
FORMAT = 1
# Pack keys for data outside the repo -> where the files live (base/datafs.hpp aliases; ASSETS.md)
KITS = {
    'kits/assetkit/': (os.environ.get('ASSETKIT_DIR') or '/Users/dfeldman/assetkit').rstrip('/') + '/',
    'kits/avatarkit/': '/Users/dfeldman/avatarkit/',
}


def source(rel):
    for k, d in KITS.items():
        if rel.startswith(k):
            return d + rel[len(k):]
    return os.path.join(REPO, rel)


def read_list(path):
    out = []
    for line in open(path):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        rel = parts[1] if parts[0] == 'GP_FILE' and len(parts) > 1 else parts[0]
        if len(parts) > 2 and parts[0] == 'GP_FILE' and parts[2] == 'missing':
            continue
        if rel.startswith(REPO + '/'):
            rel = rel[len(REPO) + 1:]
        if rel.startswith('/'):
            continue  # outside the repo: not pack data
        out.append(rel)
    return sorted(set(out))


def demand_postbake(city):
    """A pack with a missing or outdated list of places is a city without them, and nobody would see it."""
    if city and subprocess.run([sys.executable, os.path.join(REPO, 'runtime/tools/postbake.py'), '--check', city]).returncode:
        sys.exit(f'{city}: no pack before the post-bake is right')


def cmd_pack(a):
    demand_postbake(a.city)
    files = read_list(a.list)
    for ex in a.exclude or []:
        files = sorted(set(files) - set(read_list(ex)))
    os.makedirs(a.out, exist_ok=True)
    zpath = os.path.join(a.out, a.id + '.zip')
    missing, total = [], 0
    present = []
    for rel in files:
        p = source(rel)
        if os.path.isfile(p):
            present.append(rel)
            total += os.path.getsize(p)
        else:
            missing.append(rel)
    if len(present) + 1 >= 65535:
        sys.exit(f'{a.id}: {len(present)} files, over the zip limit (no zip64, ASSETS.md)')
    bbox = city_bbox(a.city)
    if a.bbox:
        v = [float(x) for x in a.bbox.split(',')]
        bbox = {'lat0': v[0], 'lon0': v[1], 'lat1': v[2], 'lon1': v[3]}
    created = datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0)
    manifest = {
        'format': FORMAT, 'id': a.id, 'kind': a.kind, 'city': a.city, 'name': a.name, 'bbox': bbox,
        'requires': a.requires or [], 'created': created.isoformat().replace('+00:00', 'Z'),
        'version': a.version or created.strftime('%Y.%m.%d-%H%M'), 'files': len(present), 'bytes': total,
    }
    tmp = zpath + '.part'
    with zipfile.ZipFile(tmp, 'w', allowZip64=False) as z:
        z.writestr('manifest.json', json.dumps(manifest, indent=1), zipfile.ZIP_DEFLATED)
        for rel in present:
            ext = os.path.splitext(rel)[1].lower()
            z.write(source(rel), rel, zipfile.ZIP_STORED if ext in STORED else zipfile.ZIP_DEFLATED)
    if os.path.getsize(tmp) >= 4 * 1024**3:
        os.remove(tmp)
        sys.exit(f'{a.id}: over 4 GB (no zip64, ASSETS.md)')
    os.replace(tmp, zpath)
    print(f'{a.id}: {len(present)} files, {total / 1e6:.1f} MB -> {os.path.getsize(zpath) / 1e6:.1f} MB zip'
          + (f', {len(missing)} missing (first: {missing[0]})' if missing else ''))


def city_bbox(city):
    """lat/lon box of a city's tiles: index.json `box` (metres east/north of `origin`), the same equirectangular
    projection the game uses (geo/projection.hpp)."""
    p = os.path.join(REPO, 'public/cities', city, 'v3/index.json')
    if not city or not os.path.isfile(p):
        return None
    import math
    j = json.load(open(p))
    o, b, R = j['origin'], j.get('box'), 6378137.0
    if not b:
        return None
    lat = lambda z: o['lat'] + math.degrees(z / R)
    lon = lambda x: o['lon'] + math.degrees(x / (R * math.cos(math.radians(o['lat']))))
    r = lambda v: round(v, 5)
    return {'lat0': r(lat(b['z0'])), 'lon0': r(lon(b['x0'])), 'lat1': r(lat(b['z1'])), 'lon1': r(lon(b['x1']))}


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def cmd_index(a):
    packs = []
    for n in sorted(os.listdir(a.out)):
        if not n.endswith('.zip'):
            continue
        p = os.path.join(a.out, n)
        with zipfile.ZipFile(p) as z:
            m = json.loads(z.read('manifest.json'))
        packs.append({'id': m['id'], 'city': m['city'], 'kind': m['kind'], 'name': m['name'], 'bbox': m['bbox'],
                      'version': m['version'], 'requires': m['requires'], 'created': m['created'],
                      'url': (a.base_url or '') + n, 'bytes': os.path.getsize(p), 'sha256': sha256(p)})
    idx = {'format': FORMAT, 'updated': datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0)
           .isoformat().replace('+00:00', 'Z'), 'packs': packs}
    with open(os.path.join(a.out, 'index.json'), 'w') as f:
        json.dump(idx, f, indent=1)
    print(f'index.json: {len(packs)} packs')


def cmd_verify(a):
    bad = 0
    with zipfile.ZipFile(a.zip) as z:
        names = [n for n in z.namelist() if n != 'manifest.json']
        for n in names:
            p = source(n)
            if not os.path.isfile(p) or open(p, 'rb').read() != z.read(n):
                bad += 1
                if bad <= 5:
                    print('differs:', n)
    print(f'{os.path.basename(a.zip)}: {len(names)} entries, {bad} differ')
    sys.exit(1 if bad else 0)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('pack')
    for k in ('id', 'kind', 'city', 'name', 'list'):
        p.add_argument('--' + k, required=True)
    p.add_argument('--requires', action='append')
    p.add_argument('--exclude', action='append')
    p.add_argument('--bbox')
    p.add_argument('--version')
    p.add_argument('--out', default=os.path.join(REPO, 'runtime/build/packs'))
    i = sp.add_parser('index')
    i.add_argument('--out', default=os.path.join(REPO, 'runtime/build/packs'))
    i.add_argument('--base-url')
    v = sp.add_parser('verify')
    v.add_argument('zip')
    a = ap.parse_args()
    {'pack': cmd_pack, 'index': cmd_index, 'verify': cmd_verify}[a.cmd](a)


if __name__ == '__main__':
    main()
