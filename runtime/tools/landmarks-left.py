#!/usr/bin/env python3
"""landmarks-left.py — which landmarks the TypeScript game has and the C++ one does not. Writes runtime/LANDMARKS-LEFT.md.

    python3 runtime/tools/landmarks-left.py [--no-build]

Nothing is guessed from the sources: the TypeScript registry is loaded and asked for its names (tools/lm-status.ts, needs node_modules
in the main checkout), the C++ game is asked which of them it builds (build/engine/world_snap ported | skyline).
Looks at the main checkout's game too (TS_REPO=...): it is often ahead of this branch."""
import collections, json, math, os, re, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PORT = os.path.join(REPO, 'runtime')
SNAP = os.path.join(PORT, 'build/engine/world_snap')
CITIES = {'paris-centre': 'paris', 'san-francisco': 'san-francisco'}   # map -> its manifest
NEAR_TOUR = 150      # metres: a tour stop this near makes a landmark urgent
BIG = 25             # metres: so does this height
ELSEWHERE = {'sf/far-clusters.ts': 'drawn by geo/far_clusters.hpp', 'sf/lyon-steps.ts': 'drawn as a stairway, geo/landmarks/sf_lyon_steps.hpp'}
SAME_STATUE = 15     # metres: another statue this near is taken for the same one


def main_checkout():
    out = subprocess.run(['git', 'rev-parse', '--path-format=absolute', '--git-common-dir'], cwd=REPO, capture_output=True, text=True)
    return os.path.dirname(out.stdout.strip())


TS = os.environ.get('TS_REPO') or main_checkout()


def load(root, name):
    path = os.path.join(root, 'public/landmarks', name)
    return json.load(open(path)) if os.path.exists(path) else []


def manifest(root, name):
    """every entry of a manifest, those of its includes in their place"""
    out = []
    for e in load(root, name):
        out += manifest(root, e['include']) if 'include' in e else [e]
    return out


def registry():
    """builder -> (file, lines of that file)"""
    with tempfile.NamedTemporaryFile(suffix='.tsv') as f:
        env = dict(os.environ, TS_REPO=TS, KEYS_OUT=f.name)
        run = [os.path.join(main_checkout(), 'node_modules/.bin/vite-node'), '--config', 'runtime/golden/vite-node.config.mjs', 'runtime/tools/lm-status.ts']
        r = subprocess.run(run, cwd=REPO, env=env, capture_output=True, text=True)
        rows = [l.split('\t') for l in open(f.name).read().splitlines()]
    if not rows:
        sys.exit('no names from TypeScript:\n' + r.stderr[-1500:])
    return {k: (file, int(n)) for k, file, _, n in rows}


def ask(mode, names):
    """the names the C++ game does not build"""
    r = subprocess.run([SNAP, mode], input='\n'.join(sorted(names)) + '\n', capture_output=True, text=True, check=True)
    return set(r.stdout.split())


def metres(a, b):
    return math.hypot((a[0] - b[0]) * 111320, (a[1] - b[1]) * 111320 * math.cos(math.radians(a[0])))


def tour_stops(city):
    path = os.path.join(PORT, 'data/cities', city, 'places/tours.json')
    return [s['at'] for t in json.load(open(path))['tours'] for s in t['stops']]


def where(e, places):
    if 'lat' in e:
        return [e['lat'], e['lon']]
    return next((places[w] for w in e.get('osm') or [] if w in places), None)


def row(city, e, what, file, lines, places, stops):
    at = where(e, places)
    d = min((metres(at, s) for s in stops), default=1e9) if at else 1e9
    why = [w for w, yes in ((f'{d:.0f} m from a tour stop', d < NEAR_TOUR), (f"{e.get('height', 0):.0f} m high", e.get('height', 0) >= BIG)) if yes]
    prio = 'high' if len(why) == 2 else 'middle' if why else 'low'
    return (['high', 'middle', 'low'].index(prio), d), f"| {prio} | {e.get('name', '')} | `{what}` | {file} | {lines or ''} | {'%.5f, %.5f' % tuple(at) if at else '?'} | {', '.join(why)} |"


def words(name):
    return {w for w in re.findall(r'\w{4,}', name.lower())} - {'place', 'fontaine', 'monument', 'statue', 'bassin', 'square', 'jardin'}


def left_out():
    """ids of the statues left out on purpose: rows `statues/ID` with the state skip in landmarks-claims.tsv"""
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(PORT, 'landmarks-claims.tsv'))]
    return {r[0][len('statues/'):] for r in rows if len(r) > 3 and r[0].startswith('statues/') and r[3] == 'skip'}


def statues_left(name, hosts, places):
    """statues of the main checkout with nothing at their place here, and how many more are left out on purpose.
    A statue attached to a host has no place of its own: it stands for the same work when it lies as far from its host's middle
    (the host's turn is not known here) and has the same model or shares a word of its name"""
    here = [e for f in ('statues', 'statues-img2glb', 'statues-generic') for e in load(REPO, f'{name}-{f}.json')]
    ids = {e.get('id') for e in here}
    spots = [(e['lat'], e['lon']) for e in here if 'lat' in e]
    at = {h['name']: where(h, places) for h in hosts if 'name' in h}
    hosted = [(at[e['attach']['to']], math.hypot(e['attach']['at'][0], e['attach']['at'][2]), e) for e in here if 'attach' in e and 'lat' not in e and at.get(e['attach']['to'])]

    def on_host(e):
        return any(abs(metres((e['lat'], e['lon']), p) - far) < SAME_STATUE and (h.get('asset') == e.get('asset') or words(h['name'].replace(h['attach']['to'], '')) & words(e['name']))
                   for p, far, h in hosted)
    out = []
    for f in ('statues', 'statues-img2glb'):
        for e in load(TS, f'{name}-{f}.json'):
            if e.get('id') not in ids and 'lat' in e and min((metres((e['lat'], e['lon']), s) for s in spots), default=1e9) > SAME_STATUE and not on_host(e):
                out.append(e)
    meant = left_out()
    return [e for e in out if e.get('id') not in meant], sum(e.get('id') in meant for e in out)


def main():
    if '--no-build' not in sys.argv:
        subprocess.run(['bash', os.path.join(PORT, 'tools/world-snap.sh'), 'build'], check=True)
    keys = registry()
    entries = {c: {id(e): e for root in (TS, REPO) for e in manifest(root, m + '.json')}.values() for c, m in CITIES.items()}
    placed = {e['procedural'] for es in entries.values() for e in es if 'procedural' in e}
    skyline = {}
    for city in CITIES:
        skyline[city] = json.load(open(os.path.join(REPO, 'public/cities', city, 'v3/index.json'))).get('skyline') or []
    no = ask('ported', set(keys) | placed)
    no_far = ask('skyline', {s['procedural'] for l in skyline.values() for s in l})
    L = ['# Landmarks the TypeScript game has and the C++ game does not',
         '', 'Written by `runtime/tools/landmarks-left.py`: run it again, do not edit. It asks both games, so a landmark leaves the list when it is built.', '',
         f'{len(keys)} builders in TypeScript, {len(placed)} of them placed by the manifests; {len(placed & no)} placed ones have no C++ builder.', '']
    for city, name in CITIES.items():
        w = load(REPO, name + '.where.json')
        places, stops, rows, seen = (w or {}).get('at', {}), tour_stops(city), [], set()
        # (geo/prepare.hpp dropLooseSigns: a sign model whose building's builder writes the name itself is not drawn, on purpose)
        lettered = {e['name'].split(' ')[0] for e in entries[city] if e.get('procedural') and e.get('osm') and e['procedural'] not in no}
        for e in entries[city]:
            if e.get('file', '').startswith('models/signs/') and e['name'].split(' ')[0] in lettered:
                continue
            what = e.get('procedural') or e.get('file')
            if not what or (what not in no and 'file' not in e) or (what, e.get('name')) in seen:
                continue
            seen.add((what, e.get('name')))
            file, n = keys.get(what, ('model file' if 'file' in e else '?', 0))
            rows.append(row(city, e, what, file, n, places, stops))
        L += [f'## {city}: placed', '']
        L += ['| priority | name | builder | file (src/render/landmarks) | lines | place | why |', '|---|---|---|---|---|---|---|'] + [r for _, r in sorted(rows)] if rows else ['None.']
        far = [s for s in skyline[city] if s['procedural'] in no_far]
        L += ['', 'Far stand-ins on the skyline that draw nothing: ' + (', '.join(f"{s['name']} (`{s['procedural']}`)" for s in far) or 'none') + '.']
        st, meant = statues_left(name, entries[city], places)
        L += ['', f'Statues placed in the main checkout with nothing within {SAME_STATUE} m here (models, no code; a fountain among them may be drawn by its builder): ' +
              ('; '.join(f"{e['name']} {e['lat']:.5f},{e['lon']:.5f}" for e in st) or 'none') + '.' +
              (f' Left out on purpose: {meant} more (landmarks-claims.tsv, `statues/...`).' if meant else ''), '']
    by = collections.defaultdict(list)
    for k in sorted(no - placed):
        by[keys[k][0]].append(k)
    L += ['## Not placed anywhere (experiments, demo pieces, builders something better replaced)', '']
    L += [f'- {f}: {", ".join(v[:6])}{" and %d more" % (len(v) - 6) if len(v) > 6 else ""}{" (%s)" % ELSEWHERE[f] if f in ELSEWHERE else ""}' for f, v in sorted(by.items(), key=lambda x: (len(x[1]), x[0]))]
    open(os.path.join(PORT, 'LANDMARKS-LEFT.md'), 'w').write('\n'.join(L) + '\n')
    print(f'{len(placed & no)} placed without a builder, {len(no_far)} far stand-ins, {len(no - placed)} not placed')


main()
