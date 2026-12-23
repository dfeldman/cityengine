#!/usr/bin/env python3
"""pack.py outdir assets/cars — the skins' pages as webp, the bodies zlib-packed (cars.bin: u32 raw size, then zlib)."""
import glob, os, shutil, struct, sys, zlib; from PIL import Image
I, O = sys.argv[1:3]; os.makedirs(O, exist_ok=True); t = 0
for f in sorted(glob.glob(I + '/skin_*.png')): o = f'{O}/{os.path.basename(f)[:-4]}.webp'; Image.open(f).save(o, quality=84, alpha_quality=90, exact=True, method=6); t += os.path.getsize(o)
b = open(I + '/cars.bin', 'rb').read(); z = zlib.compress(b, 9); open(O + '/cars.bin', 'wb').write(struct.pack('<I', len(b)) + z); print('skins %.1f MB, bodies %.1f MB' % (t / 1e6, len(z) / 1e6))
