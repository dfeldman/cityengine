#!/usr/bin/env python3
"""masks-header.py heads.json — writes geo/bridge_masks_data.hpp: the Pont Neuf's five heads, two levels each (heads.json: build/statues-recipe/heads.py in Blender).
Made from Paris Musées' photographs of the original stones (CC0): Mascaron du Pont Neuf, S3053, S3053BIS, S3054 (1 of 7), S3055 (1 of 8), S3056BIS."""
import json, os, sys
H = json.load(open(sys.argv[1])); P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); o = ['// written by port/tools/masks-header.py; do not edit. Heads from Paris Musées\' photographs of the original stones (CC0).', '#pragma once', '#include <cstddef>', '#include <cstdint>', 'namespace geo { namespace masks {', 'struct Head { int nv, nt, depth; const int16_t* v; const uint16_t* f; };   // v: x, y, z in thousandths of the height, and the light that gets in (0..255)']
for k, L in enumerate(H):
    for n, h in enumerate(L):
        v = [c for x in h['v'] for c in (x[0], x[1], max(0, x[2]), round(255 * (x[3] / 255) ** 2))]; f = [i for t in h['f'] for i in t]
        o += [f'inline const int16_t V{k}{n}[] = {{{",".join(map(str, v))}}};', f'inline const uint16_t F{k}{n}[] = {{{",".join(map(str, f))}}};']
o.append(f'inline const Head HEADS[{len(H)}][2] = {{' + ', '.join('{' + ', '.join(f'{{{len(h["v"])}, {len(h["f"])}, {max(x[2] for x in h["v"])}, V{k}{n}, F{k}{n}}}' for n, h in enumerate(L)) + '}' for k, L in enumerate(H)) + '};')
o += [f'inline const size_t HEAD_COUNT = {len(H)};', '}}', '']; open(P + '/geo/bridge_masks_data.hpp.tmp', 'w').write('\n'.join(o)); os.replace(P + '/geo/bridge_masks_data.hpp.tmp', P + '/geo/bridge_masks_data.hpp'); print(sum(map(len, o)) // 1024, 'kB')
