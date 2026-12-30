#!/usr/bin/env python3
"""flux-round.py — everybody's pictures from FLUX.2 klein on ml1 in one go (tools/flux-wishes.txt). The main session clears the card first.
  python3 runtime/tools/flux-round.py OUT [test] [only=NAME,NAME]     test: one picture, timed. It turns image mode on and, at the end or when it fails, everything off again."""
import json, os, shlex, subprocess, sys, time
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); a = [x for x in sys.argv[1:] if '=' not in x and x != 'test']; out = a[0]; os.makedirs(out, exist_ok=True); only = next((x[5:].split(',') for x in sys.argv if x.startswith('only=')), None)
TILE = 'Photograph of a flat surface texture: %s. Seen exactly straight on, fills the whole frame edge to edge, even overcast light without shadows, uniform detail everywhere, no objects, no border, no perspective, no text. Sharp, high detail.'
FLAT = 'Photograph, exactly straight on, of %s. It fills the whole frame edge to edge, flat even light without shadows or reflections, worn by weather, no hands, no background, no real brands. Sharp.'
ssh = lambda c: subprocess.run(['ssh', '-o', 'BatchMode=yes', 'ml1.internal', c], capture_output=True)
ART = ' Printed advertising artwork seen flat, edge to edge, clear empty area for a headline, professional art direction, no text, no letters, no numbers, no logo, no real brand, no frame, no real person.'
jobs = []
for l in open(PORT + '/tools/flux-wishes.txt'):
    if l[0] in '#\n': continue
    h, m, n, what = [x.strip() for x in l.split('|')]; kind, name = h.split()
    size = tuple(map(int, m.split('x'))) if kind == 'w' else (1024, 1024)     # w: poster art, the wish is the whole prompt, second field the size
    if not only or name in only: jobs += [(name, i, what + ART if kind == 'w' else (TILE if kind == 't' else FLAT) % what, size) for i in range(int(n))]
if 'test' in sys.argv: jobs = jobs[:1]
r = ssh('mlmode image'); print(r.stdout.decode()[-200:], r.stderr.decode()[-200:])
try:
    for name, i, p, (wide, high) in jobs:
        t = time.time(); r = ssh('curl -sf -m 300 http://localhost:9000/api/image -H "Content-Type: application/json" -d ' + shlex.quote(json.dumps({'prompt': p, 'width': wide, 'height': high, 'steps': 4, 'seed': 100 + i * 7})))
        ok = r.returncode == 0 and r.stdout[:4] == b'\x89PNG'; print(name, i, f'{time.time() - t:.1f} s', 'ok' if ok else 'FAILED', flush=True)
        if ok: open(f'{out}/{name}_{i}.png', 'wb').write(r.stdout)
finally: print(ssh('mlmode off').stdout.decode()[-100:])
