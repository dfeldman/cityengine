"""
Statues the game still draws as a generic figure (or by a procedural builder), with the reason each has no model,
where the pipeline left one (owner, 2026-12-04). Writes docs/landmarks/KNOWN_MISSING_STATUES.md.

Inputs:
  rows.json      from tools/procedural-statues.ts --json=rows.json  (every OSM figure and its class)
  report.json    from tools/img2glb-statues.ts --dry --report=report.json  (each img2glb model's fate)
  ../assetkit/statues_to_model/paris/<slug>/about.md + photos   (the photo search: tools/paris-statues.ts)
  ../assetkit/models/img2glb/paris.json                          (review batches, give-ups and their attempt notes)
  ../assetkit/public/img2glb/paris/<id>/meta.json                (each made model's location)

  python3 tools/known-missing-statues.py rows.json report.json
"""
import json, os, re, sys, unicodedata, math
from collections import defaultdict

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
AK = os.path.join(ROOT, '..', 'assetkit')
FOLDERS = os.path.join(AK, 'statues_to_model', 'paris')
META = os.path.join(AK, 'public', 'img2glb', 'paris')
# a photo folder or a model this close, with a name that agrees, is the work; this close, any name
MATCH_M, MATCH_ANY_M = 60, 8

rows_doc = json.load(open(sys.argv[1]))
report = json.load(open(sys.argv[2]))['report']
batch = json.load(open(os.path.join(AK, 'models', 'img2glb', 'paris.json')))
items = {i['id']: i for i in batch['items']}
review = json.load(open(os.path.join(AK, 'models', 'img2glb', 'paris.review.json')))
def photo_rejected(mid):
    # (as lib/state.py photo_rejected: the photo the model was made from was rejected on the review page, or another preferred)
    mp = os.path.join(META, mid, 'meta.json')
    if not os.path.exists(mp): return False
    f = os.path.basename(json.load(open(mp)).get('extra', {}).get('img2glb', {}).get('image', {}).get('imageFile') or '')
    pref = review.get('preferred', {}).get(mid)
    return bool(f) and (f in review.get('photos', {}).get(mid, []) or bool(pref and pref != f))

def norm(s):
    s = unicodedata.normalize('NFD', s or '')
    return re.sub(r'\s+', ' ', re.sub(r'[^a-z0-9]+', ' ', ''.join(c for c in s if not unicodedata.combining(c)).lower())).strip()
def slug(s): return re.sub(r'^-|-$', '', re.sub(r'[^a-z0-9]+', '-', norm(s)))[:60]
STOP = {'de', 'du', 'des', 'la', 'le', 'les', 'et', 'a', 'au', 'aux', 'l', 'd', 'statue', 'buste', 'monument', 'the', 'of', 'en', 'sur'}
def toks(s): return {t for t in norm(s).split() if len(t) > 1 and t not in STOP}
def alike(a, b):
    ta, tb = toks(a), toks(b)
    return bool(ta and tb) and len(ta & tb) / min(len(ta), len(tb)) >= 0.5
def dist(a, b, c, d): return math.hypot((b - d) * 73270, (a - c) * 111320)

# the photo folders
folders = {}
for f in os.listdir(FOLDERS):
    p = os.path.join(FOLDERS, f)
    if not os.path.isdir(p): continue
    about = os.path.join(p, 'about.md')
    name, lat, lon, txt = f, None, None, ''
    if os.path.exists(about):
        txt = open(about).read()
        m = re.match(r'# (.+)', txt); name = m.group(1).strip() if m else f
        m = re.search(r'Location: .*?\((-?[\d.]+), (-?[\d.]+)\)', txt)
        if m: lat, lon = float(m.group(1)), float(m.group(2))
    photos = [x for x in os.listdir(p) if re.search(r'\.(jpe?g|png|webp|tiff?)$', x, re.I)]
    folders[f] = dict(name=name, lat=lat, lon=lon, photos=len(photos), txt=txt)
# the made models' own points
for mid in report:
    mp = os.path.join(META, mid, 'meta.json')
    if os.path.exists(mp):
        loc = json.load(open(mp)).get('extra', {}).get('model', {}).get('location')
        if loc and mid in folders and folders[mid]['lat'] is None: folders[mid]['lat'], folders[mid]['lon'] = loc['lat'], loc['lon']

def find_folder(r):
    s = slug(r['name']) if r['name'] else None
    best = None
    for fid, f in folders.items():
        if f['lat'] is None: continue
        d = dist(r['lat'], r['lon'], f['lat'], f['lon'])
        ok = (d < MATCH_M and r['name'] and alike(r['name'], f['name'])) or d < MATCH_ANY_M
        if ok and (best is None or d < best[1]): best = (fid, d)
    if best: return best[0]
    if s and s in folders and (folders[s]['lat'] is None or dist(r['lat'], r['lon'], folders[s]['lat'], folders[s]['lon']) < 400): return s
    return None

def attempts_note(fid):
    it = items.get(fid)
    if not it or not it.get('attempts'): return ''
    notes = [a.get('note') for a in it['attempts'] if a.get('note')]
    return ('; tries: ' + ' / '.join(notes[:3])) if notes else ''

def reason(r):
    """(bucket, detail): the bucket is the reason's family, for grouping"""
    if r.get('vase'): return ('a vase', 'tagged a sculpture, noted a vase: drawn as an abstract sculpture, which will do', None)
    fid = find_folder(r)
    if fid is None:
        if not r['name']: return ('unnamed', 'unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only', None)
        if r['group'] != 'Paris': return ('never surveyed', 'never looked for (no survey of this area)', None)
        return ('not on the list', 'no photo folder found for it (not on the statue list, or its name/position there differs)', None)
    f = folders[fid]
    rep = report.get(fid)
    if rep:
        st, why = rep['status'], rep.get('reason') or rep.get('note') or ''
        if st == 'placed': return ('placed but not matched', f'model {fid} is placed, but not within 6 m of this OSM point: check its position', fid)
        if st == 'unpublished' and photo_rejected(fid): return ('photo rejected in review', f'model {fid} was made from a photo since rejected on the review page: needs a new photo and a remake', fid)
        if st == 'unpublished': return ('made, not published', f'model {fid} made but {why} (paris.sizes.json): not uploaded to the index, so not placed', fid)
        if st == 'unmade': return ('in a batch, never made', f'{fid}: in review batch {rep["batch"]} but {why}', fid)
        if 'given up' in why: return ('given up in review', f'{fid}: given up in review{attempts_note(fid)}', fid)
        if why.startswith('override:'):
            w = why[len('override: '):]
            fam = 'rejected: bad model' if re.search(r'bad model|missing|broken', w) else 'rejected: wrong photo' if re.search(r'photo|print|Brussels|head', w) else 'rejected: duplicate' if 'same model' in w else 'rejected: other'
            return (fam, f'{fid}: {w}{attempts_note(fid)}', fid)
        if 'Versailles' in why: return ('Versailles: model held back', f'model {fid} exists; img2glb-statues.ts skips Versailles ("out of scope for now")', fid)
        if 'outside the paris-centre detail box' in why: return ('model outside the detail box', f'model {fid} exists but its point is outside the detail box ({why})', fid)
        return ('skipped at placement', f'{fid}: {why}', fid)
    if fid in items and items[fid].get('giveUp'): return ('given up in review', f'{fid}: given up{attempts_note(fid)}', fid)
    if f['photos'] == 0: return ('no photo', f'no usable photograph found ({fid}/ has none)', fid)
    return ('photos, never modelled', f'{f["photos"]} photo(s) in {fid}/ but never put in a review batch', fid)

ORDER = ['no photo', 'unnamed', 'not on the list', 'photos, never modelled', 'in a batch, never made', 'made, not published', 'photo rejected in review', 'given up in review',
         'rejected: bad model', 'rejected: wrong photo', 'rejected: duplicate', 'rejected: other', 'skipped at placement', 'placed but not matched',
         'model outside the detail box', 'Versailles: model held back', 'never surveyed', 'a vase']
EXPLAIN = {
    'a vase': 'OSM tags it artwork_type=sculpture with a note or description saying vase (the Tuileries flank each statue with two). The generic sculpture drawn there stands in for it; no figure model is wanted.',
    'no photo': 'The photo search (tools/paris-statues.ts, Wikimedia Commons by category or geotag within 200 m) found nothing usable.',
    'unnamed': 'OSM gives no name; the statue list only took named works, so nobody looked for photos.',
    'not on the list': 'Named, but no photo folder matches it by name and position. Possibly a name or position mismatch between OSM and the list, or added to OSM since.',
    'photos, never modelled': 'Photographs were gathered but the work never went into an img2glb review batch.',
    'in a batch, never made': 'In a review batch, but no model is on the Mac: not made on ml1, or not copied back.',
    'made, not published': 'PIPELINE GAP: a model exists in assetkit, but has no height in paris.sizes.json, so it was never uploaded to the index and img2glb-statues.ts does not place it. Sizing and publishing these is the cheapest win.',
    'photo rejected in review': 'A model was made, but from a photo later rejected on the review page (a painting, the wrong work, a poor shot); the pipeline will not size or publish it until it is remade from a new photo.',
    'given up in review': 'Given up after attempts in review (notes from paris.json).',
    'rejected: bad model': 'A model was made but rejected in review (override in data/statues/paris-img2glb-overrides.json).',
    'rejected: wrong photo': 'Rejected: the source photo showed something else.',
    'rejected: duplicate': 'Rejected as the same model as another.',
    'rejected: other': 'Rejected in review for another reason.',
    'skipped at placement': 'A model exists but tools/img2glb-statues.ts skipped it when placing (reason given).',
    'placed but not matched': 'A model is placed, but more than 6 m from the OSM point: the generic figure probably still stands beside it.',
    'model outside the detail box': 'A model exists, but its point is outside the modelled area.',
    'Versailles: model held back': 'A model exists, but tools/img2glb-statues.ts skips everything west of lon 2.2 ("Versailles: out of scope for now"). Lifting that would place these.',
    'never surveyed': 'This area was never surveyed for statues.',
}

missing = [r for r in rows_doc['rows'] if r['cls'] in ('generic', 'doubled', 'roundabout')]
out = defaultdict(lambda: defaultdict(list))
for r in missing:
    b, d, fid = reason(r)
    if r['cls'] == 'doubled' and b in ('unnamed', 'not on the list', 'never surveyed'): b, d = 'placed but not matched', f'GLB {r["why"]}: the generic figure probably still stands beside it'
    if r['cls'] == 'roundabout': d = 'on a roundabout island (a generic roundabout monument stands in); ' + d
    out[r['group']][b].append((r, d))

L = ['# Known missing statues', '',
     f'Generated {__import__("datetime").date.today()} by tools/known-missing-statues.py from tools/procedural-statues.ts (which OSM figures the game draws generically) and the',
     'assetkit statue pipeline records (photo folders, review batches, give-ups, overrides, sizes). See docs/landmarks/PROCEDURAL-STATUES.md for all classes.', '',
     'Paris proper was meant to be done completely, so every Paris row here is a gap with a reason: no photo, or something in the pipeline. ',
     'La Défense and Versailles were never surveyed comprehensively, so their gaps are expected. (Versailles\' named works did go through the photo search, as tools/paris-statues.ts section V, so many have a photo folder or even a model held back.)', '',
     'A "missing" statue here is one drawn as the generic figure on a plinth (render/paris/street.ts), one on a roundabout island, or one with a GLB too far off',
     'to hide the generic figure. Indoor works and works owned by a procedural landmark builder are not counted (the builders are listed at the end).', '',
     '## Summary', '', '| Reason | ' + ' | '.join(['Paris', 'La Défense', 'Versailles', 'Other regions']) + ' |', '|---|---|---|---|---|']
groups = ['Paris', 'La Défense', 'Versailles', 'Other regions']
for b in ORDER:
    if any(out[g].get(b) for g in groups): L.append(f'| {b} | ' + ' | '.join(str(len(out[g].get(b, []))) for g in groups) + ' |')
L.append('| **total** | ' + ' | '.join(str(sum(len(v) for v in out[g].values())) for g in groups) + ' |')
korder = {'statue': 0, 'sculpture': 1, 'bust': 2}
for g in groups:
    if not out[g]: continue
    L += ['', f'## {g}']
    for b in ORDER:
        rs = out[g].get(b)
        if not rs: continue
        rs.sort(key=lambda x: (not x[0]['name'], korder.get(x[0]['kind'], 3), x[0]['name']))
        L += ['', f'### {g}: {b} ({len(rs)})', '', EXPLAIN[b], '', '| Work | Kind | Sculptor | lat, lon | OSM | Reason |', '|---|---|---|---|---|---|']
        for r, d in rs:
            L.append(f"| {(r['name'] or '(unnamed)').replace('|', '/')} | {r['kind']} | {r['artist'].replace('|', '/')} | {r['lat']:.5f}, {r['lon']:.5f} | {r['osm']} | {d.replace('|', '/')} |")
bl = [b for b in rows_doc['builders'] if not b['glbs']]
L += ['', f'## Statues built procedurally by a landmark builder, no GLB ({len(bl)})', '',
      'Hand-built on purpose; listed in case a model is wanted. Reason: built from primitives by the named builder.', '', '| Entry | Builder | lat, lon |', '|---|---|---|']
for b in sorted(bl, key=lambda b: b['name']):
    L.append(f"| {b['name'].replace('|', '/')} | {b['procedural']} | {'%.5f, %.5f' % (b['lat'], b['lon']) if b.get('lat') is not None else ''} |")
p = os.path.join(ROOT, 'docs', 'landmarks', 'KNOWN_MISSING_STATUES.md')
open(p, 'w').write('\n'.join(L) + '\n')
for g in groups: print(g, {b: len(v) for b, v in out[g].items()})
print('wrote', p)
