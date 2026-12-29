#!/usr/bin/env python3
"""Writes "keepOut" of data/cities/<city>/places/zoo-herds.json: the buildings and motor roads inside each herd's paddock (the same file), which its animals keep off. From the local OpenStreetMap extracts, through osmium.
python3 tools/zoo-keepouts.py [folder with ile-de-france-latest.osm.pbf and norcal-latest.osm.pbf]"""
import json, math, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, 'postbake')]; import places; OSM = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser('~/cityengine/tools/cache/osm')
WIDE = {'trunk': 8, 'motorway': 9, 'primary': 6, 'secondary': 5, 'tertiary': 4.5, 'unclassified': 4, 'residential': 4, 'living_street': 3.5, 'service': 2.5, 'trunk_link': 4, 'motorway_link': 4}   # half widths, m


def inside(p, q):
    c = False; j = len(q) - 1
    for i in range(len(q)):
        if (q[i][1] > p[1]) != (q[j][1] > p[1]) and p[0] < (q[j][0] - q[i][0]) * (p[1] - q[i][1]) / (q[j][1] - q[i][1]) + q[i][0]: c = not c
        j = i
    return c


CITIES = ('san-francisco', 'paris-centre')


def places_file(city):
    return os.path.join(places.folder(city), 'zoo-herds.json')


def main():
    out = []
    lists = {c: json.load(open(places_file(c), encoding='utf-8')) for c in CITIES}
    herds = [(h['name'], [tuple(p) for p in h['ring']]) for c in CITIES for h in lists[c]['herds']]
    with tempfile.TemporaryDirectory() as tmp:
        for reg, f, sign in (('p', 'ile-de-france', 1), ('s', 'norcal', -1)):
            mine = [h for h in herds if h[1][0][1] * sign > 0]; ex = []
            for i, (n, r) in enumerate(mine): ex.append({'output': f'{reg}{i}.osm.pbf', 'bbox': [min(p[1] for p in r) - .0006, min(p[0] for p in r) - .0006, max(p[1] for p in r) + .0006, max(p[0] for p in r) + .0006]})
            open(f'{tmp}/{reg}.json', 'w').write(json.dumps({'directory': tmp, 'extracts': ex})); subprocess.run(['osmium', 'extract', '-c', f'{tmp}/{reg}.json', f'{OSM}/{f}-latest.osm.pbf'], check=True, capture_output=True)
            for i, (n, ring) in enumerate(mine):
                N = {}; la, lo = ring[0]; kx = 111320 * math.cos(math.radians(la)); L = lambda p: ((p[1] - lo) * kx, (p[0] - la) * 111320); P = [L(p) for p in ring]; seen = set()
                for l in subprocess.run(['osmium', 'cat', '-f', 'opl', f'{tmp}/{reg}{i}.osm.pbf'], capture_output=True, text=True).stdout.splitlines():
                    d = {x[0]: x[1:] for x in l.split(' ')[1:] if x}
                    if l[0] == 'n' and d.get('y'): N[l.split(' ')[0][1:]] = (float(d['y']), float(d['x']))
                    if l[0] != 'w' or not d.get('T'): continue
                    tag = dict(x.split('=', 1) for x in d['T'].split(',') if '=' in x); q = [N[k] for k in (x[1:].split('x')[0] for x in d.get('N', '').split(',')) if k in N]
                    b = 'building' in tag and tag['building'] != 'no' and len(q) > 3; w = WIDE.get(tag.get('highway', '')) if tag.get('tunnel', 'no') == 'no' and tag.get('covered', 'no') == 'no' else None
                    if not (b or w): continue
                    m = [L(p) for p in q]; hit = False
                    for u, v in zip(m, m[1:]):
                        k = int(math.dist(u, v)) + 1; hit = hit or any(inside((u[0] + (v[0] - u[0]) * j / k, u[1] + (v[1] - u[1]) * j / k), P) for j in range(k + 1))
                    if hit or (b and inside(P[0], m)): out.append((n, 0 if b else w, q[:-1] if b else q))
    for c in CITIES:
        own = {h['name'] for h in lists[c]['herds']}
        lists[c]['keepOut'] = [{'herd': n, 'road': w, 'line': [[round(a, 6), round(o, 6)] for a, o in q]} for n, w, q in out if n in own]
        places.write_source(c, 'zoo-herds', lists[c])
    import collections; print(len(out), 'keep-outs;', dict(collections.Counter(n + (' road' if w else '') for n, w, q in out)))


main()
