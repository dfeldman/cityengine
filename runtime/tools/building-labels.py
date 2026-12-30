#!/usr/bin/env python3
"""building-labels.py -- what a model read off street photographs of buildings (bakery/lib/city-model/buildings/paris-looks.json, by tools/paris-looks.py) -> the list the game reads
(runtime/data/cities/paris-centre/places/building-labels.json, geo/hand_looks.hpp fromLabel): without the notes and whatever changes nothing. After it: postbake.py CITY places."""
import json, os

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KEPT = ('confidence', 'wall', 'trim', 'ground', 'material', 'windows', 'balconies', 'bands', 'fins', 'colour_panels', 'glass', 'fits_in')

with open(os.path.join(REPO, 'bakery/lib/city-model/buildings/paris-looks.json')) as f:
    labels = json.load(f)
lines = []
for number, label in labels.items():
    row = {k: label[k] for k in KEPT if label.get(k) not in (None, '', False) or k == 'fits_in' and k in label}
    if label.get('paris'):
        row['old_town'] = True   # inside Paris proper: Haussmann is the common case
    lines.append(f'  "{number}": ' + json.dumps(row, ensure_ascii=False))
with open(os.path.join(REPO, 'runtime/data/cities/paris-centre/places/building-labels.json'), 'w') as f:
    f.write('{\n' + ',\n'.join(lines) + '\n}\n')
print(len(lines), 'buildings')
