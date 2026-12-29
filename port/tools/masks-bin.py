#!/usr/bin/env python3
"""masks-bin.py heads.json — writes assets/bridges/masks.bin (read by geo/bridge_masks_file.hpp): the Pont Neuf's five heads, two levels each (heads.json: build/statues-recipe/heads.py in Blender).
Made from Paris Musées' photographs of the original stones (CC0): Mascaron du Pont Neuf, S3053, S3053BIS, S3054 (1 of 7), S3055 (1 of 8), S3056BIS."""
import struct, json, os, sys
H = json.load(open(sys.argv[1])); P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
o = b'MSK1' + struct.pack('<i', len(H))
for L in H:
    for h in L:
        v = [c for x in h['v'] for c in (x[0], x[1], max(0, x[2]), round(255 * (x[3] / 255) ** 2))]; f = [i for t in h['f'] for i in t]
        o += struct.pack('<3i', len(h['v']), len(h['f']), max(x[2] for x in h['v'])) + struct.pack(f'<{len(v)}h', *v) + struct.pack(f'<{len(f)}H', *f)
out = P + '/assets/bridges/masks.bin'
open(out + '.tmp', 'wb').write(o); os.replace(out + '.tmp', out); print(len(o) // 1024, 'kB')
