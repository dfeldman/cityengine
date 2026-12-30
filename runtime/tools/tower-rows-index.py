#!/usr/bin/env python3
"""tower-rows-index.py — writes runtime/data/landmarks/index.json: the names in each set of tower rows (geo/landmarks/tower_rows.hpp).
Run it after adding or removing a row. A name may be in one set only."""
import json, os, sys

DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'data/landmarks')
sets, seen = {}, {}
for f in sorted(os.listdir(DIR)):
    if f.endswith('.json') and f != 'index.json':
        name = f[:-5]
        sets[name] = sorted(json.load(open(os.path.join(DIR, f))))
        for k in sets[name]:
            if k in seen:
                sys.exit(f'{k} is in {seen[k]} and in {name}')
            seen[k] = name
with open(os.path.join(DIR, 'index.json'), 'w') as o:
    o.write('{\n' + ',\n'.join(f'  "{n}": {json.dumps(k)}' for n, k in sets.items()) + '\n}\n')
print(', '.join(f'{n} {len(k)}' for n, k in sets.items()))
