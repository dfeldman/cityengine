# What a model read off street photographs of buildings, as the game reads it (geo/hand_looks.hpp fromLabel): without the notes and whatever
# changes nothing. From runtime/tools/building-labels.py.
import json, os
import job

KEPT = ('confidence', 'wall', 'trim', 'ground', 'material', 'windows', 'balconies', 'bands', 'fins', 'colour_panels', 'glass', 'fits_in')
(looks,) = os.listdir(job.folder('looks'))
labels = job.read('looks', looks)
lines = []
for number, label in labels.items():
    row = {k: label[k] for k in KEPT if label.get(k) not in (None, '', False) or k == 'fits_in' and k in label}
    if label.get(job.params['old_town']):
        row['old_town'] = True   # the old style of the town is the common case there
    lines.append(f'  "{number}": ' + json.dumps(row, ensure_ascii=False))
job.write('building-labels.json', ('{\n' + ',\n'.join(lines) + '\n}\n').encode())
