#!/usr/bin/env python3
"""phone-pools.py NAME... : what holds the memory in a measured ride, MB, by minute: footprint; metal = all the graphics card's; of it textures and buffers of the renderer; heap in use and held; rest = footprint less metal less held"""
import os, re, sys
R = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build/ios/runs')
for n in sys.argv[1:]:
    rows = [dict(re.findall(r'(\w+)=(\S+)', l)) | {'ph': l.split()[2]} for l in open(f'{R}/{n}.out', errors='replace') if l.startswith('PHONE t=') and 'metal=' in l]
    print(f"== {n}: peak {max((float(r['mem']) for r in rows), default=0):.0f} at t={max(rows, key=lambda r: float(r['mem']))['t'] if rows else '-'}\n  t  phase  mem metal  tex  buf  heap  held  rest tiles")
    last = -99
    for r in rows:
        t = float(r['t'])
        if t - last < (4 if r['ph'] == 'load' else 60): continue
        last = t; f = lambda k: float(r[k]); print(f"{t:4.0f} {r['ph']:5} {f('mem'):5.0f} {f('metal'):5.0f} {f('tex'):5.0f} {f('buf'):4.0f} {f('heap'):5.0f} {f('held'):5.0f} {f('mem') - f('metal') - f('held'):5.0f} {r['tiles']}")
