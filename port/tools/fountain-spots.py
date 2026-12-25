#!/usr/bin/env python3
"""The generic fountains' water, as "spot" lines of tune/sound/zones.conf (run again when the lists change).

  python3 tools/fountain-spots.py

Reads ../public/landmarks/<city>-fountains-generic.json and rewrites the block between the two marks. High jets and
wide bowls are loud and heard 60 m; a trough or a small basin with a thin spout is "fountain.small", heard 25 m.
"""
import collections, json, math, os, re

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONF = os.path.join(HERE, 'tune/sound/zones.conf')
CITIES = (('paris', 'paris'), ('san-francisco', 'sf'))
SMALL_ACROSS, SMALL_JET = 3.0, 1.0      # m: a basin narrower than this, with no jet higher than that, is a small one
LEVEL, PER_JET, PER_ACROSS, MOST = .4, .1, .01, .8     # loudness: at least, more a metre of jet, more a metre of basin, at most
SAME = 12.0                             # m: a spot already there is the same fountain
A, B = '# >>> generic fountains (tools/fountain-spots.py writes these)', '# <<< generic fountains'

text = open(CONF, encoding='utf-8').read()
text = re.sub(re.escape(A) + '.*?' + re.escape(B) + r'\n?', '', text, flags=re.S).rstrip('\n') + '\n'
have = [(m[1], float(m[2]), float(m[3])) for m in re.finditer(r'^spot fountain\S*\s+(\S+)\s+(\S+)\s+(\S+)', text, re.M)]
out, n = [], collections.Counter()
for name, city in CITIES:
    for f in json.load(open(os.path.join(HERE, '../public/landmarks/%s-fountains-generic.json' % name))):
        lat, lon, P = f['lat'], f['lon'], f['pieces']
        if any(c == city and math.hypot((a - lat) * 111200, (o - lon) * 111200 * math.cos(math.radians(lat))) < SAME for c, a, o in have): n[city, 'there already'] += 1; continue
        across = max([max(p['w'], p['d']) for p in P if p['kind'] == 'pool'] or [0]); jet = max([p['height'] for p in P if p['kind'] == 'jet'] or [0])
        small = across < SMALL_ACROSS and jet < SMALL_JET
        level = .5 if small else min(MOST, LEVEL + PER_JET * jet + PER_ACROSS * across)
        out.append('spot %-14s %-5s %.5f %.5f %.2f 0 generic' % ('fountain.small' if small else 'fountain', city, lat, lon, level)); n[city, 'small' if small else 'large'] += 1
open(CONF, 'w', encoding='utf-8').write(text + A + '\n' + '\n'.join(out) + '\n' + B + '\n')
print(dict(n))
